// This file is part of the brlaser printer driver.
//
// Copyright 2013 Peter De Wachter
//
// brlaser is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// brlaser is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with brlaser.  If not, see <http://www.gnu.org/licenses/>.

#include <errno.h>
#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <cups/cups.h>
#include <cups/raster.h>
#include <algorithm>
#include <cctype>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <array>
#include <map>
#include <set>
#include "config.h"
#include "job.h"
#include "dither.h"
#include "lut.h"
#include "smooth.h"
#include "debug.h"

#ifndef O_BINARY
#define O_BINARY 0
#endif


namespace {

// Values of the resolution mode in cupsInteger[12]: 0 normal, 2 HQ1200 (as
// before), and the 300x600dpi modes of the original filters, which print a
// 300 dpi raster at 600 dpi (every pixel doubled to 2x2 plus edge smoothing,
// see smooth.h). In mode 3 the dither tile is indexed on the 600 dpi grid, in
// mode 4 its rows are indexed on the 300 dpi grid.
const unsigned kModeDoubled600 = 3;
const unsigned kModeDoubled300Rows = 4;
// Mode 5: true 1200 dpi (the "1200dpi" / "1200dpiFullSpeed" choices of the
// 2290, 5000 and 5450 PPDs), as opposed to HQ 1200 (mode 2).
const unsigned kModeTrue1200 = 5;
const unsigned kMaxJobStyle = 12;
// The older filters (job styles 8-12): the table is named
// from the pieces in the header, <cupsString0>-<cupsString1><filter><cupsString3>.bin
// (resolution and halftone letter P, G, C or T for Photo, Graphics, Chart/Graph
// or Text, for example 0600-G5240.bin, and an optional variant such as -old for
// the models whose tables differ), which keeps the PPD lines short.
const char *legacy_filter_name(unsigned style) {
  static const char *names[] = { "2140", "2030", "1030", "5240", "5340" };
  return style >= 8 && style <= 12 ? names[style - 8] : nullptr;
}

// The 2290 and 5000 filters (job styles 4 and 6) print every envelope size
// rotated by 180 degrees: the gray raster is rotated before it is dithered,
// the padding stays where it is.
bool rotates_page(const cups_page_header2_t &header) {
  static const std::set<std::string> envelopes = {
    "EnvDL", "EnvC5", "Env10", "EnvMonarch", "EnvYou4", "EnvChou3", "EnvChou4"
  };
  return (header.cupsInteger[9] == 4 || header.cupsInteger[9] == 6)
         && envelopes.count(header.cupsPageSizeName) != 0;
}
// cupsInteger[8] flags: bit 0 = send the constant sleep settings (models of
// styles 4-7 without a Sleep Time option), bit 1 = send AVOIDMAILBOXFULL
// (style 6 models that have the option), bits 2-5 = see kFlagWidth32,
// kFlagShortTray, kFlagHalfRows and kFlagSmallPaperSet.
const unsigned kFlagAutosleep = 1;
const unsigned kFlagMailbox = 2;
// Bit 2: the original filter rounds the raster width up to a multiple of 32
// pixels before adding the padding (2140).
const unsigned kFlagWidth32 = 4;
// Bit 3: the 1030 filter's older models send the short tray commands
// (ESC&l1H); bit 4: they print the 1200 dpi mode with every other line only.
const unsigned kFlagShortTray = 8;
const unsigned kFlagHalfRows = 16;
// Bit 5: the model offers only the eight sizes of the FAX-2810N; its filter
// names the envelopes after JIS B5.
const unsigned kFlagSmallPaperSet = 32;

bool is_doubled_mode(unsigned mode) {
  return mode == kModeDoubled600 || mode == kModeDoubled300Rows;
}

cups_raster_t *ras;
volatile sig_atomic_t interrupted = 0;


void sigterm_handler(int sig) {
  interrupted = 1;
}


bool next_line(std::vector<uint8_t> &buf) {
  if (interrupted) {
    return false;
  }
  return cupsRasterReadPixels(ras, buf.data(), buf.size()) == buf.size();
}

bool plain_ascii_string(const char *str) {
  bool result = true;
  for (; result && *str; str++) {
    result = *str >= 32 && *str <= 126;
  }
  return result;
}

std::string ascii_job_name(const char *job_id, const char *job_user, const char *job_name) {
  std::array<const char *, 3> parts = {{
    job_id,
    job_user,
    job_name
  }};
  std::string result;
  for (const char *part : parts) {
    if (*part && plain_ascii_string(part)) {
      if (!result.empty()) {
        result += '/';
      }
      result += part;
    }
  }
  if (result.empty()) {
    result = "brlaser";
  }
  const int max_size = 79;
  if (result.size() > max_size) {
    result.resize(max_size);
  }
  return result;
}

// The older filters (styles 8-12) have no paper name for some sizes and send
// the name of another size (captured for every size of their PPDs). Some also
// print a narrower page centered on the paper they name, which moves every
// line right by the number of bytes measured at 300, 600 and 1200 dpi (the
// rounding is not understood well enough to calculate it).
struct legacy_paper {
  const char *name;
  int shift_bytes[3];
};
typedef std::map<std::string, legacy_paper> legacy_paper_map;

const legacy_paper_map &legacy_papers(unsigned style, bool small_set) {
  static const legacy_paper_map none;
  static const legacy_paper_map small = {
    { "EnvYou4", { "JISB5", { 57, 113, 226 } } },
    { "EnvChou3", { "JISB5", { 46, 92, 184 } } }
  };
  if (style == 9 && small_set) {
    return small;
  }
  // Identical for the 2140, 2030, 1030, 5240 and 5340 filters (captured for
  // every size of their PPDs); the sizes a PPD does not offer never occur.
  static const legacy_paper_map common = {
    { "A5Rotated", { "A4", { 0, 0, 0 } } },
    { "ISOB6", { "A5", { 17, 34, 69 } } },
    { "3x5", { "MONARCH", { 17, 33, 66 } } },
    { "EnvYou4", { "B5", { 53, 105, 210 } } },
    { "EnvChou3", { "B5", { 42, 83, 166 } } },
    { "210x405mm", { "A4LONG", { 0, 0, 0 } } },
    { "2.75x5", { "MONARCH", { 21, 42, 85 } } },
    { "3.75x6.75", { "MONARCH", { 3, 5, 10 } } },
    { "Statement", { "C5", { 17, 33, 66 } } }
  };
  // The 1030 filter also prints Postcard on a wider paper.
  static const legacy_paper_map s10 = [] {
    legacy_paper_map map = common;
    map["Postcard"] = { "A6", { 4, 7, 14 } };
    return map;
  }();
  return style == 10 ? s10 : style >= 8 && style <= 12 ? common : none;
}

// Extra pixels in front of every line (a whole number of bytes).
int legacy_centering(const cups_page_header2_t &header) {
  const legacy_paper_map &papers = legacy_papers(
      header.cupsInteger[9], (header.cupsInteger[8] & kFlagSmallPaperSet) != 0);
  auto it = papers.find(header.cupsPageSizeName);
  if (it == papers.end()) {
    return 0;
  }
  const unsigned dpi = header.HWResolution[0];
  return 8 * it->second.shift_bytes[dpi == 300 ? 0 : dpi == 600 ? 1 : 2];
}

page_params build_page_params(const cups_page_header2_t &header) {
  // Indexed by MediaPosition. The PCL commands are the ones the original
  // Brother filters send for each tray (Auto, Tray 1-5, MP tray, Manual);
  // the PJL names are sent in addition.
  struct source {
    const char *pjl;
    const char *pcl;
  };
  static const std::array<source, 8> sources = {{
    { "AUTO", "\033&l7H" },
    { "T1", "\033&l1h1001H" },
    { "T2", "\033&l5h1001H" },
    { "T3", "\033&l8h1001H" },
    { "T4", "\033&l9h1001H" },
    { "T5", "\033&l10h1001H" },
    { "MP", "\033&l4h1001H" },
    { "MANUAL", "\033&l2H" }
  }};
  // PPD PageSize keyword to the PJL PAPER name the original filters send, and
  // the PCL paper size codes of job styles 1/5, 3 and 4/6 (captured for every
  // size of the PPDs of these filters; 0 = none).
  struct size_info {
    const char *pjl;
    int pcl_style1;
    int pcl_style3;
    // Styles 4 and 6 (2290, 5000); captured for every size of their PPDs.
    int pcl_style46;
  };
  static const std::map<std::string, size_info> sizes = {
    { "A4", { "A4", 0, 26, 26 } },
    { "Letter", { "LETTER", 0, 2, 2 } },
    { "Legal", { "LEGAL", 0, 3, 3 } },
    { "IndiaLegal", { "", 0, 0, 1047 } },
    { "MexicanLegal", { "", 0, 0, 1046 } },
    { "Executive", { "EXECUTIVE", 0, 1, 1 } },
    { "A5", { "A5", 0, 1025, 1025 } },
    { "A5Rotated", { "A5L", 0, 1042, 1042 } },
    { "A6", { "A6", 0, 0, 1026 } },
    { "ISOB5", { "B5", 0, 100, 100 } },
    { "ISOB6", { "B6", 0, 0, 0 } },
    { "B6", { "JISB6", 0, 0, 44 } },
    { "Env10", { "COM10", 0, 0, 81 } },
    { "EnvDL", { "DL", 0, 0, 90 } },
    { "EnvC5", { "C5", 0, 0, 91 } },
    { "EnvMonarch", { "MONARCH", 0, 0, 80 } },
    { "3x5", { "P3X5", 0, 0, 1039 } },
    { "FanFoldGermanLegal", { "FOLIO", 0, 1038, 1038 } },
    { "EnvPRC5Rotated", { "DLL", 0, 0, 0 } },
    { "B5", { "JISB5", 0, 45, 45 } },
    { "Postcard", { "POSTCARD", 0, 0, 71 } },
    { "EnvYou4", { "ENVYOU4", 0, 0, 1040 } },
    { "EnvChou3", { "ENVCHOU3", 0, 0, 1044 } },
    { "EnvChou4", { "", 0, 0, 1045 } },
    { "210x270mm", { "270MM", 1043, 1043, 1043 } },
    { "195x270mm", { "SIXTEENK195X270", 0, 34, 34 } },
    { "184x260mm", { "SIXTEENK184X260", 0, 89, 89 } },
    { "197x273mm", { "ROC16K", 0, 17, 17 } },
    // "A4 Long" of the 2140 and 5340 PPDs; the old filters' names are in legacy_papers.
    { "210x405mm", { "", 0, 0, 0 } },
    // Sizes of the 2030, 1030 and 5240 PPDs only; their PJL names come from
    // legacy_papers.
    { "2.75x5", { "", 0, 0, 0 } },
    { "3.75x6.75", { "", 0, 0, 0 } },
    { "Statement", { "", 0, 0, 0 } }
  };


  page_params p = { };
  p.num_copies = header.NumCopies;
  p.resolution = header.HWResolution[0];
  if (is_doubled_mode(header.cupsInteger[12])) {
    p.resolution *= 2;
  }
  p.page_speed = header.cupsInteger[12];
  p.economode = header.cupsInteger[10];
  // 100 is "no adjustment"; an unset value means the PPD has no density
  // option or "Default" is chosen, and no density lines are sent.
  p.density_set = header.cupsInteger[11] != 0;
  p.density_adjust = p.density_set ? int(header.cupsInteger[11]) - 100 : 0;
  p.style = header.cupsInteger[9] <= kMaxJobStyle ? int(header.cupsInteger[9]) : 0;
  p.true_1200 = header.cupsInteger[12] == kModeTrue1200;
  p.quiet_mode = header.cupsInteger[1] != 0;
  p.avoid_mailbox_full = header.cupsInteger[2] != 0;
  p.older_model = (header.cupsInteger[8] & kFlagShortTray) != 0;
  const bool small_set = (header.cupsInteger[8] & kFlagSmallPaperSet) != 0;
  p.autosleep = (header.cupsInteger[8] & kFlagAutosleep) != 0;
  p.mailbox_line = (header.cupsInteger[8] & kFlagMailbox) != 0;
  {
    // Indexed by cupsInteger[3]: the PJL OUTBIN names the original filters
    // send for the output bin option of the 5000 filter.
    static const std::array<const char *, 8> bins = {{
      "AUTO", "UPPER", "OPTIONALOUTPUTBIN1", "OPTIONALOUTPUTBIN2",
      "OPTIONALOUTPUTBIN3", "OPTIONALOUTPUTBIN4", "ALLSTACKER", "ALLSORTER"
    }};
    p.outbin = bins[header.cupsInteger[3] < bins.size() ? header.cupsInteger[3] : 0];
  }
  p.less_paper_curl = (header.cupsInteger[14] == 1);
  // Style 8 (2140) has Reduce Paper Curl and Improve Toner Fixing as two
  // independent options; the second one sets cupsInteger[4].
  p.fix_intensity_up = (header.cupsInteger[14] == 2)
                       || (p.style == 8 && header.cupsInteger[4] != 0);
  p.transfer_level_up = header.cupsInteger[15] != 0;
  p.mediatype = header.MediaType;
  // The filters of styles 8-12 send THICK2 for Bond paper as well.
  if (p.style >= 8 && p.mediatype == "BOND") {
    p.mediatype = "THICK2";
  }
  p.duplex = header.Duplex;
  p.tumble = header.Tumble;

  const source &src = sources[header.MediaPosition < sources.size()
                              ? header.MediaPosition : 0];
  p.sourcetray = src.pjl;
  p.sourcetray_pcl = src.pcl;
  if (p.style == 10 && (header.cupsInteger[8] & kFlagShortTray)) {
    // The older 1030 models write the shorter tray commands.
    static const std::array<const char *, 8> pcl = {{
      "\033&l7H", "\033&l1H", "\033&l4H", "\033&l8H", "\033&l9H",
      "\033&l10H", "\033&l4H", "\033&l2H"
    }};
    p.sourcetray_pcl = pcl[header.MediaPosition < pcl.size() ? header.MediaPosition : 0];
  }

  auto size_it = sizes.find(header.cupsPageSizeName);
  if (size_it != sizes.end()) {
    p.papersize = size_it->second.pjl;
    if (p.style >= 8) {
      const legacy_paper_map &papers = legacy_papers(p.style, small_set);
      auto special = papers.find(header.cupsPageSizeName);
      if (special != papers.end()) {
        p.papersize = special->second.name;
      }
    }
    p.paper_pcl = p.style == 3 ? size_it->second.pcl_style3
                : (p.style == 1 || p.style == 5) ? size_it->second.pcl_style1
                : (p.style == 4 || p.style == 6) ? size_it->second.pcl_style46
                : 0;
  } else {
    fprintf(stderr, "WARNING: " PACKAGE ": Unknown page size \"%s\"; "
                    "sending PAPER = A4.\n", header.cupsPageSizeName);
    p.papersize = "A4";
  }

  return p;
}

// White padding in pixels around the 8-bit raster, from cupsString2 as
// "left,top,right,bottom". An empty string means no padding.
struct padding {
  int left = 0;
  int top = 0;
  int right = 0;
  int bottom = 0;
};

bool parse_padding(const char (&field)[64], padding &out) {
  const char *end = std::find(field, field + sizeof(field), '\0');
  const std::string text(field, end);
  if (end == field + sizeof(field)) {
    return false;
  }
  if (text.empty()) {
    out = padding();
    return true;
  }
  int *values[] = {&out.left, &out.top, &out.right, &out.bottom};
  size_t pos = 0;
  for (int i = 0; i < 4; ++i) {
    size_t used = 0;
    if (pos >= text.size() || !std::isdigit(static_cast<unsigned char>(text[pos]))) {
      return false;
    }
    unsigned long value = std::stoul(text.substr(pos), &used);
    if (value > 10000) {
      return false;
    }
    *values[i] = static_cast<int>(value);
    pos += used;
    if (i < 3) {
      if (pos >= text.size() || text[pos] != ',') {
        return false;
      }
      ++pos;
    }
  }
  return pos == text.size();
}

}  // namespace


int main(int argc, char *argv[]) {
  fprintf(stderr, "INFO: %s version %s\n", PACKAGE, VERSION);

  if (argc != 6 && argc != 7) {
      fprintf(stderr, "ERROR: rastertobrlaser job-id user title copies options [file]\n");
      fprintf(stderr, "INFO: This program is a CUPS filter. It is not intended to be run manually.\n");
      return 1;
  }
  const char *job_id = argv[1];
  const char *job_user = argv[2];
  const char *job_name = argv[3];
  // const int job_copies = atoi(argv[4]);
  // const char *job_options = argv[5];
  const char *job_filename = argv[6];
  // const char *job_charset = getenv("CHARSET");

  signal(SIGTERM, sigterm_handler);
  signal(SIGPIPE, SIG_IGN);

  int fd = STDIN_FILENO;
  if (job_filename) {
    fd = open(job_filename, O_RDONLY | O_BINARY);
    if (fd < 0) {
      fprintf(stderr, "ERROR: " PACKAGE ": Unable to open raster file\n");
      return 1;
    }
  }

#ifdef __OpenBSD__
  if (pledge("stdio", nullptr) != 0) {
    fprintf(stderr, "ERROR: " PACKAGE ": pledge failed\n");
    return 1;
  }
#endif

  ras = cupsRasterOpen(fd, CUPS_RASTER_READ);
  if (!ras) {
    fprintf(stderr, "DEBUG: " PACKAGE ": Cannot read raster data. Most likely an earlier filter in the pipeline failed.\n");
    return 1;
  }

  {
    job job(stdout, ascii_job_name(job_id, job_user, job_name));
    cups_page_header2_t header;

    std::unique_ptr<ditherer> dither;
    std::string active_lut;
    page_params last_page = { };
    int last_lines = 0;
    int last_linesize = 0;

    while (!interrupted && cupsRasterReadHeader2(ras, &header)) {
      // Dither 8-bit grayscale to the packed 1-bit form used by the encoder;
      // retain the existing 1-bit input path.
      const bool is_8bit = (header.cupsBitsPerPixel == 8
                            && header.cupsBitsPerColor == 8
                            && header.cupsNumColors == 1
                            && (header.cupsColorSpace == CUPS_CSPACE_W
                                || header.cupsColorSpace == CUPS_CSPACE_K));

      // The 1-bit limit of 10000 bytes per line equals 80000 pixels.
      const bool bogus = is_8bit
          ? (header.cupsWidth == 0
             || header.cupsBytesPerLine < header.cupsWidth
             || header.cupsBytesPerLine > 80000)
          : (header.cupsBitsPerPixel != 1
             || header.cupsBitsPerColor != 1
             || header.cupsNumColors != 1
             || header.cupsBytesPerLine > 10000);
      if (bogus) {
        fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Bogus raster data.\n", job.pages() + 1);
        dump_page_header(header);
        return 1;
      }
      const bool doubled = is_doubled_mode(header.cupsInteger[12]);
      // The older 1030 models print their 1200 dpi mode ("1200 x 600 dpi") with
      // every other line only.
      const bool half_rows = (header.cupsInteger[8] & kFlagHalfRows) != 0
                             && header.HWResolution[0] == 1200;
      if (doubled && (!is_8bit || header.cupsWidth > 40000
                      || header.cupsHeight > 40000)) {
        fprintf(stderr, "ERROR: " PACKAGE ": Page %d: The 300x600dpi mode needs "
                        "an 8-bit raster of at most 40000 x 40000 pixels.\n",
                job.pages() + 1);
        dump_page_header(header);
        return 1;
      }
      if (header.cupsInteger[9] > kMaxJobStyle) {
        fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid job style in "
                        "raster header: %u.\n", job.pages() + 1,
                header.cupsInteger[9]);
        return 1;
      }
      padding pad;
      // The older filters (styles 8-12) also shift 1-bit rasters (the
      // "Generic" halftone choice, which CUPS already dithered).
      const bool legacy_1bit = !is_8bit && header.cupsInteger[9] >= 8;
      if ((is_8bit || legacy_1bit) && parse_padding(header.cupsString[2], pad)) {
        pad.left += legacy_centering(header);
      } else if (is_8bit || legacy_1bit) {
        fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid padding in "
                        "raster header; expected \"left,top,right,bottom\".\n",
                job.pages() + 1);
        return 1;
      }
      if (is_8bit) {
        unsigned mode = header.cupsInteger[13];
        const char *legacy_name = legacy_filter_name(header.cupsInteger[9]);
        if (mode > 1 && !legacy_name) {
          fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid dithering "
                          "mode in raster header: %u.\n", job.pages() + 1, mode);
          dump_page_header(header);
          return 1;
        }
        // The table name: one string, or for the older filters two pieces.
        auto field = [&header](int index, std::string &out) {
          const char *name = header.cupsString[index];
          const char *limit = name + sizeof(header.cupsString[index]);
          const char *end = std::find(name, limit, '\0');
          out.assign(name, end);
          return !(end == name || end == limit || out == "." || out == ".."
                   || out.find_first_of("/\\") != std::string::npos
                   || std::any_of(name, end, [](unsigned char ch) {
                        return ch < 32 || ch == 127;
                      }));
        };
        std::string filename, second;
        bool valid = field(legacy_name ? 0 : mode, filename);
        if (valid && legacy_name) {
          valid = field(1, second);
          std::string variant;
          if (valid && header.cupsString[3][0] != '\0') {
            valid = field(3, variant);
          }
          filename += "-" + second + legacy_name + variant + ".bin";
        }
        if (!valid) {
          fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid or missing %s "
                          "LUT filename in raster header.\n",
                  job.pages() + 1, legacy_name ? "resolution/halftone" : mode == 0 ? "Graphics" : "Text");
          return 1;
        }
        // Prefer the original LUT file; fall back to the generated
        // approximation only when the file does not exist.
        if (!dither || filename != active_lut) {
          const std::string path = std::string(BRLASER_LUT_DIR) + "/" + filename;
          struct stat st;
          if (stat(path.c_str(), &st) != 0 && errno == ENOENT) {
            std::unique_ptr<lut> generator = make_generated_lut(filename);
            if (!generator) {
              fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Cannot load LUT: "
                              "%s does not exist and no generated LUT is "
                              "available for %s. Extract Brother's tables "
                              "with scripts/lut-extraction/extract-luts.sh "
                              "and copy them to %s.\n", job.pages() + 1,
                      path.c_str(), filename.c_str(), BRLASER_LUT_DIR);
              return 1;
            }
            fprintf(stderr, "INFO: " PACKAGE ": %s not found; using the "
                            "generated approximation.\n", path.c_str());
            dither = ditherer::from_tile(generator->generate());
          } else {
            std::string error;
            dither = ditherer::load(path, error);
            if (!dither) {
              fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Cannot load LUT: %s.\n",
                      job.pages() + 1, error.c_str());
              return 1;
            }
          }
          active_lut = filename;
        }
      }
      if (job.pages() == 0) {
        fprintf(stderr, "DEBUG: " PACKAGE ": Page header of first page\n");
        dump_page_header(header);
      }

      int linesize;
      int encoded_lines = header.cupsHeight;
      job::nextline_fn nextline;
      if (is_8bit && doubled) {
        // 300x600dpi: the whole page is read first, because the edge
        // smoothing needs the length of vertical edge runs. Padding is given
        // on the 600 dpi grid. Any padding bytes after cupsWidth are ignored.
        const int width = header.cupsWidth;
        const int height = header.cupsHeight;
        const bool invert = (header.cupsColorSpace == CUPS_CSPACE_W);
        const unsigned row_divisor =
            header.cupsInteger[12] == kModeDoubled300Rows ? 2 : 1;
        const int padded_width = pad.left + 2 * width + pad.right;
        if (padded_width > 80000 || pad.top % row_divisor != 0) {
          fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid padding or "
                          "line too wide for the 300x600dpi mode.\n",
                  job.pages() + 1);
          return 1;
        }
        linesize = (padded_width + 7) / 8;
        auto density = std::make_shared<std::vector<uint8_t>>(
            static_cast<size_t>(width) * height);
        std::vector<uint8_t> raw(header.cupsBytesPerLine);
        for (int y = 0; y < height; ++y) {
          if (interrupted
              || cupsRasterReadPixels(ras, raw.data(), raw.size()) != raw.size()) {
            fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Short raster data.\n",
                    job.pages() + 1);
            return 1;
          }
          uint8_t *row = density->data() + static_cast<size_t>(y) * width;
          for (int x = 0; x < width; ++x) {
            row[x] = invert ? 255 - raw[x] : raw[x];
          }
        }
        auto flags = std::make_shared<std::vector<uint8_t>>(
            smooth_edges(*density, width, height));
        dither->start_page(pad.left, pad.top, row_divisor);

        std::vector<uint8_t> gray(padded_width);
        std::vector<uint8_t> force(padded_width);
        int rows_done = 0;
        const int top = pad.top;
        const int left = pad.left;
        nextline = [&dither, density, flags, gray, force, width, height, left,
                    top, rows_done](std::vector<uint8_t> &buf) mutable -> bool {
          const int r = rows_done++;
          std::fill(gray.begin(), gray.end(), 0);
          std::fill(force.begin(), force.end(), 0);
          if (r >= top && r < top + 2 * height) {
            const size_t src = static_cast<size_t>((r - top) / 2) * width;
            for (int x = 0; x < width; ++x) {
              const uint8_t d = (*density)[src + x];
              const uint8_t f = (*flags)[src + x];
              gray[left + 2 * x] = gray[left + 2 * x + 1] = d;
              force[left + 2 * x] = f & 1;
              force[left + 2 * x + 1] = (f >> 1) & 1;
            }
          }
          dither->dither_line(gray, force, buf);
          return true;
        };
        encoded_lines = pad.top + 2 * header.cupsHeight + pad.bottom;
      } else if (is_8bit) {
        // The reader dithers each 8-bit line into the packed 1-bit form
        // before it reaches the encoder. Any padding bytes after cupsWidth
        // are read but ignored.
        const int width = header.cupsWidth;
        const int bytes_per_line = header.cupsBytesPerLine;
        const bool invert = (header.cupsColorSpace == CUPS_CSPACE_W);
        const int raster_width = (header.cupsInteger[8] & kFlagWidth32)
                                     ? (width + 31) & ~31 : width;
        int padded_width = pad.left + raster_width + pad.right;
        if (padded_width > 80000) {
          fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Padded line too wide.\n",
                  job.pages() + 1);
          return 1;
        }
        if (header.cupsInteger[9] >= 4 && header.cupsInteger[9] <= 7
            && header.HWResolution[0] == 1200) {
          // Mode 1032 lines are a whole number of 16-bit words; the original
          // filters add one more (empty) word.
          padded_width = ((padded_width + 15) & ~15) + 16;
        }
        linesize = (padded_width + 7) / 8;
        dither->start_page(pad.left, pad.top);

        std::vector<uint8_t> raw(bytes_per_line);
        std::vector<uint8_t> gray(padded_width);
        int rows_read = 0;
        const int top = pad.top;
        const int height = half_rows ? (header.cupsHeight + 1) / 2 : header.cupsHeight;
        const int left = pad.left;
        // Rotated pages are read completely first.
        std::shared_ptr<std::vector<uint8_t>> page;
        if (rotates_page(header)) {
          if (static_cast<size_t>(bytes_per_line) * height > (size_t(1) << 30)) {
            fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Page too large to "
                            "rotate.\n", job.pages() + 1);
            return 1;
          }
          page = std::make_shared<std::vector<uint8_t>>(
              static_cast<size_t>(bytes_per_line) * height);
          for (int y = 0; y < height; ++y) {
            if (interrupted
                || cupsRasterReadPixels(ras, page->data() + static_cast<size_t>(y) * bytes_per_line,
                                        bytes_per_line) != bytes_per_line) {
              fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Short raster data.\n",
                      job.pages() + 1);
              return 1;
            }
          }
        }
        std::vector<uint8_t> skipped(half_rows ? bytes_per_line : 0);
        nextline = [&dither, raw, skipped, gray, width, invert, left, top, height,
                    rows_read, page, bytes_per_line, half_rows](std::vector<uint8_t> &buf) mutable -> bool {
          const bool in_raster = rows_read >= top && rows_read < top + height;
          const int raster_row = rows_read - top;
          ++rows_read;
          if (in_raster && page) {
            const uint8_t *src = page->data()
                + static_cast<size_t>(height - 1 - raster_row) * bytes_per_line;
            for (int x = 0; x < width; ++x) {
              const uint8_t v = src[width - 1 - x];
              gray[left + x] = invert ? 255 - v : v;
            }
          } else if (in_raster) {
            if (interrupted
                || cupsRasterReadPixels(ras, raw.data(), raw.size()) != raw.size()) {
              return false;
            }
            // The ditherer expects ink density, 255 = black. CUPS_CSPACE_W is
            // luminance, so invert it; CUPS_CSPACE_K already matches.
            for (int x = 0; x < width; ++x) {
              gray[left + x] = invert ? 255 - raw[x] : raw[x];
            }
            if (half_rows) {
              // The odd lines are read and dropped.
              cupsRasterReadPixels(ras, skipped.data(), skipped.size());
            }
          } else {
            std::fill(gray.begin(), gray.end(), 0);
          }
          dither->dither_line(gray, buf);
          return true;
        };
        encoded_lines = pad.top + (half_rows ? (header.cupsHeight + 1) / 2 : header.cupsHeight)
                        + pad.bottom;
      } else if (legacy_1bit && (pad.left != 0 || half_rows)) {
        if (pad.left % 8 != 0 || pad.top != 0 || pad.bottom != 0
            || pad.right != 0) {
          fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Padding of a 1-bit "
                          "raster must be whole bytes at the left only.\n",
                  job.pages() + 1);
          return 1;
        }
        const int shift = pad.left / 8;
        const int bytes_per_line = header.cupsBytesPerLine;
        linesize = bytes_per_line + shift;
        if (half_rows) {
          encoded_lines = (header.cupsHeight + 1) / 2;
        }
        std::vector<uint8_t> raw(bytes_per_line);
        nextline = [raw, shift, bytes_per_line, half_rows](std::vector<uint8_t> &buf) mutable -> bool {
          if (interrupted
              || cupsRasterReadPixels(ras, raw.data(), raw.size()) != raw.size()) {
            return false;
          }
          buf.assign(shift + bytes_per_line, 0);
          std::copy(raw.begin(), raw.end(), buf.begin() + shift);
          if (half_rows) {
            // Only every other line is printed; the rest is read and dropped.
            cupsRasterReadPixels(ras, raw.data(), raw.size());
          }
          return true;
        };
      } else {
        linesize = header.cupsBytesPerLine;
        nextline = next_line;
      }

      last_page = build_page_params(header);
      last_lines = encoded_lines;
      last_linesize = linesize;
      job.encode_page(last_page, encoded_lines, linesize, nextline);
      fprintf(stderr, "PAGE: %d %d\n", job.pages(), header.NumCopies);
    }

    // The older filters (styles 8-12) finish a two-sided job with an odd
    // number of pages with an empty page.
    if (!interrupted && last_lines > 0 && last_page.duplex
        && last_page.style >= 8 && job.pages() % 2 == 1) {
      job.encode_page(last_page, last_lines, last_linesize,
                      [](std::vector<uint8_t> &buf) {
                        std::fill(buf.begin(), buf.end(), 0);
                        return true;
                      });
      fprintf(stderr, "PAGE: %d 1\n", job.pages());
    }

    if (job.pages() == 0) {
      fprintf(stderr, "ERROR: " PACKAGE ": No pages were found.\n");
    }
  }

  fflush(stdout);
  if (ferror(stdout)) {
    fprintf(stderr, "DEBUG: " PACKAGE ": Could not write print data. Most likely the CUPS backend failed.\n");
    return 1;
  }
  return 0;
}
