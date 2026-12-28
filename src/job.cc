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

#include "job.h"
#include <assert.h>
#include <assert.h>
#include <algorithm>
#include <vector>
#include "line.h"
#include "block.h"


job::job(FILE *out, const std::string &job_name)
    : out_(out),
      job_name_(job_name),
      page_params_(),
      pages_(0) {
  // Delete dubious characters from job name
  std::replace_if(job_name_.begin(), job_name_.end(), [](char c) {
      return c < 32 || c >= 127 || c == '"' || c == '\\';
    }, ' ');
}

job::~job() {
  if (pages_ != 0) {
    end_job();
  }
}

// The 2030 and 1030 filters (styles 9 and 10) write no job name: the job is
// the page header and a closing UEL.
static bool has_job_name(int style) {
  return style != 9 && style != 10;
}

void job::begin_job(int style) {
  if (!has_job_name(style)) {
    return;
  }
  for (int i = 0; i < 128; ++i) {
    putc(0, out_);
  }
  fprintf(out_, "\033%%-12345X@PJL\n");
  fprintf(out_, "@PJL JOB NAME=\"%s\"\n", job_name_.c_str());
}

void job::end_job() {
  if (!has_job_name(page_params_.style)) {
    fprintf(out_, "\033%%-12345X");
    return;
  }
  fprintf(out_, "\033%%-12345X@PJL\n");
  fprintf(out_, "@PJL EOJ NAME=\"%s\"\n", job_name_.c_str());
  fprintf(out_, "\033%%-12345X\n");
}

namespace {

// What differs between the job headers of the older filters (captured from
// the originals, see analysis/model-expansion/INSTRUCTIONS.md):
//   ras:        the RAS1200MODE line and its value at 1200 dpi (none for the
//               5240 and 5340, which send RESOLUTION = 1200 and PAPERFEEDSPEED)
//   resolution_at_1200: PJL RESOLUTION is also sent at 1200 dpi
//   feed_speed: PAPERFEEDSPEED line (FULL; HALF at true 1200 dpi)
//   curl:       LESSPAPERCURL and FIXINTENSITYUP lines
//   double_manual: the manual tray command is sent twice
//   media_assign: how the MEDIATYPE line writes the equals sign
struct legacy_style {
  const char *ras;
  bool resolution_at_1200;
  bool feed_speed;
  bool curl;
  bool double_manual;
  const char *media_assign;
};

const legacy_style *legacy_style_of(int style) {
  static const legacy_style table[] = {
    /* 8  2140 */ { "TRUE", false, false, true, false, "=" },
    /* 9  2030 */ { "TRUE", false, false, false, true, " = " },
    /* 10 1030 */ { "ON", false, false, false, true, " = " },
    /* 11 5240 */ { nullptr, true, true, false, true, " = " },
    /* 12 5340 */ { nullptr, true, true, true, false, "=" },
  };
  return style >= 8 && style <= 12 ? &table[style - 8] : nullptr;
}

}  // namespace

void job::write_legacy_header() {
  const legacy_style &st = *legacy_style_of(page_params_.style);
  const bool is_1200 = page_params_.resolution == 1200;
  fprintf(out_, "\033%%-12345X@PJL\n");
  if (st.ras) {
    const char *on = (page_params_.style == 10 && !page_params_.older_model) ? "TRUE" : st.ras;
    fprintf(out_, "@PJL SET RAS1200MODE = %s\n", is_1200 ? on : "OFF");
  }
  if (st.resolution_at_1200 || !is_1200) {
    fprintf(out_, "@PJL SET RESOLUTION = %d\n", page_params_.resolution);
  }
  if (st.feed_speed) {
    fprintf(out_, "@PJL SET PAPERFEEDSPEED = %s\n",
            page_params_.true_1200 ? "HALF" : "FULL");
  }
  fprintf(out_, "@PJL SET ECONOMODE = %s\n",
          page_params_.economode ? "ON" : "OFF");
  if (st.curl) {
    fprintf(out_, "@PJL SET LESSPAPERCURL=%s\n",
            page_params_.less_paper_curl ? "ON" : "OFF");
    fprintf(out_, "@PJL SET FIXINTENSITYUP=%s\n",
            page_params_.fix_intensity_up ? "ON" : "OFF");
  }
  fprintf(out_, "@PJL SET MEDIATYPE%s%s\n", st.media_assign,
          page_params_.mediatype.c_str());
  fprintf(out_, "@PJL SET ORIENTATION = PORTRAIT\n");
  fprintf(out_, "@PJL SET PAPER = %s\n", page_params_.papersize.c_str());
  fprintf(out_, "@PJL SET PAGEPROTECT = AUTO\n");
  fprintf(out_, "@PJL ENTER LANGUAGE = PCL\n");
  fputs("\033E", out_);
  fputs(page_params_.sourcetray_pcl.c_str(), out_);
  if (st.double_manual && page_params_.sourcetray == "MANUAL") {
    fputs(page_params_.sourcetray_pcl.c_str(), out_);
  }
  fprintf(out_, "\033&l%dX", std::max(1, page_params_.num_copies));
}

// The original filters write slightly different job headers. All of them
// are reproduced from captures:
//   style 0 (rastertobrother2130): PJL RESOLUTION, PAPERFEEDSPEED, SOURCETRAY,
//           PJL PAPER; ESC&u<res>D at the end of the PCL setup.
//   style 1 (1110, 1210): PJL RESOLUTION (PAPERFEEDSPEED only at 1200 dpi),
//           constant TRANSFERLEVELUP/TRANSFERLEVEL, sleep settings, PJL PAPER,
//           an optional ESC&l<n>A; no resolution command in PCL.
//   style 2 (1110P): like style 1 without PJL RESOLUTION; PCL ESC&u<res>D and
//           ESC*t<res>R after the duplex command.
//   style 3 (1200P): like style 2 without PJL PAPER; PCL paper size ESC&l<n>A.
//   style 4 (2290): like style 1 with the resolution names HQ1200/TR1200,
//           QUIETMODE, MEDIATYPECHECK = OFF, OUTBIN, no PJL PAPER, and in PCL
//           ESC&u<res>D ESC*t<res>R followed by ESC&l<n>A.
//   style 5 (2300): like style 1 (numeric resolution) with QUIETMODE and
//           PJL PAPER only.
//   style 6 (5000): like style 4 with MEDIATYPECHECK = ON, AVOIDMAILBOXFULL,
//           the selected OUTBIN and no ESC&u/ESC*t.
//   style 7 (5450): numeric resolution, PAPERFEEDSPEED at every resolution
//           (HALF at true 1200 dpi), TRANSFERLEVELUP from "Reduce Ghosting",
//           PJL PAPER only.
//   styles 8-12 (the older filters 2140, 2030, 1030, 5240 and 5340): see
//           legacy_style and write_legacy_header.
void job::write_page_header() {
  const int style = page_params_.style;
  if (legacy_style_of(style)) {
    write_legacy_header();
    return;
  }
  const bool named_resolution = style == 4 || style == 6;
  const bool constant_transfer = style >= 1 && style <= 6;
  const bool has_sleep_lines = (style >= 1 && style <= 3)
                               || (style >= 4 && page_params_.autosleep);
  const bool has_pjl_paper = style == 0 || style == 1 || style == 2
                             || style == 5 || style == 7;
  const bool has_pjl_resolution = style == 0 || style == 1 || style >= 4;
  fprintf(out_, "\033%%-12345X@PJL\n");
  if (has_pjl_resolution) {
    if (named_resolution && page_params_.resolution == 1200) {
      fprintf(out_, "@PJL SET RESOLUTION = %s\n",
              page_params_.true_1200 ? "TR1200" : "HQ1200");
    } else {
      fprintf(out_, "@PJL SET RESOLUTION = %d\n", page_params_.resolution);
    }
  }
  if (style == 0) {
    // The original driver sends FULL at every resolution; HALF is only
    // possible in 1200 dpi mode when page_speed is 0.
    fprintf(out_, "@PJL SET PAPERFEEDSPEED = %s\n",
            (page_params_.resolution == 1200 && !page_params_.page_speed)
                ? "HALF" : "FULL");
  } else if (style == 7) {
    fprintf(out_, "@PJL SET PAPERFEEDSPEED = %s\n",
            page_params_.true_1200 ? "HALF" : "FULL");
  } else if ((style == 1 || style >= 4) && page_params_.resolution == 1200) {
    fprintf(out_, "@PJL SET PAPERFEEDSPEED = FULL\n");
  }
  fprintf(out_, "@PJL SET ECONOMODE = %s\n",
          page_params_.economode ? "ON" : "OFF");
  if ((style == 4 || style == 5 || style == 6) && page_params_.quiet_mode) {
    fprintf(out_, "@PJL SET QUIETMODE = ON\n");
  }
  fprintf(out_, "@PJL SET LESSPAPERCURL=%s\n",
          page_params_.less_paper_curl ? "ON" : "OFF");
  fprintf(out_, "@PJL SET FIXINTENSITYUP=%s\n",
          page_params_.fix_intensity_up ? "ON" : "OFF");
  if (style == 0 || style == 7) {
    fprintf(out_, "@PJL SET TRANSFERLEVELUP=%s\n",
            page_params_.transfer_level_up ? "ON" : "OFF");
  }
  if (style == 0) {
    fprintf(out_, "@PJL SET SOURCETRAY = %s\n",
            page_params_.sourcetray.c_str());
  } else if (constant_transfer) {
    fprintf(out_, "@PJL SET TRANSFERLEVELUP=ON\n");
    fprintf(out_, "@PJL TRANSFERLEVEL=0\n");
  }
  if (style == 4 || style == 6) {
    fprintf(out_, "@PJL SET MEDIATYPECHECK = %s\n", style == 4 ? "OFF" : "ON");
  }
  fprintf(out_, "@PJL SET MEDIATYPE = %s\n",
          page_params_.mediatype.c_str());
  if (page_params_.density_set) {
    fprintf(out_, "@PJL SET DENSITY = %d\n", page_params_.density_adjust);
    fprintf(out_, "@PJL SET DEVBIASADJUST = %d\n", page_params_.density_adjust);
  }
  if (has_sleep_lines) {
    fprintf(out_, "@PJL DEFAULT AUTOSLEEP = ON\n");
    fprintf(out_, "@PJL DEFAULT TIMEOUTSLEEP = 1\n");
    fprintf(out_, "@PJL SET AUTOSLEEP = ON\n");
    fprintf(out_, "@PJL SET TIMEOUTSLEEP = 1\n");
  }
  if (style == 6 && page_params_.mailbox_line) {
    fprintf(out_, "@PJL SET AVOIDMAILBOXFULL = %s\n",
            page_params_.avoid_mailbox_full ? "ON" : "OFF");
  }
  if (style == 4 || style == 6) {
    fprintf(out_, "@PJL SET OUTBIN = %s\n", page_params_.outbin.c_str());
  }
  fprintf(out_, "@PJL SET ORIENTATION = PORTRAIT\n");
  if (has_pjl_paper) {
    fprintf(out_, "@PJL SET PAPER = %s\n", page_params_.papersize.c_str());
  }
  fprintf(out_, "@PJL SET PAGEPROTECT = AUTO\n");
  fprintf(out_, "@PJL ENTER LANGUAGE = PCL\n");

  // Same order as the original driver: reset, duplex, paper, resolution, tray,
  // copies. PCL duplex binding: 0 off, 1 long edge, 2 short edge (tumble).
  fputs("\033E", out_);
  if (page_params_.duplex) {
    fputs(page_params_.tumble ? "\033&l2S" : "\033&l1S", out_);
  } else {
    fputs("\033&l0S", out_);
  }
  if (style == 4) {
    fprintf(out_, "\033&u%dD\033*t%dR", page_params_.resolution,
            page_params_.resolution);
  }
  if (page_params_.paper_pcl) {
    fprintf(out_, "\033&l%dA", page_params_.paper_pcl);
  }
  if (style == 2 || style == 3) {
    fprintf(out_, "\033&u%dD\033*t%dR", page_params_.resolution,
            page_params_.resolution);
  }
  fputs(page_params_.sourcetray_pcl.c_str(), out_);
  fprintf(out_, "\033&l%dX",
          std::max(1, page_params_.num_copies));

  if (style == 0) {
    fprintf(out_, "\033&u%dD",
            page_params_.resolution);
  }
}

void job::encode_page(const page_params &page_params,
                      int lines,
                      int linesize,
                      nextline_fn nextline) {
  if (pages_ == 0) {
    begin_job(page_params.style);
  }
  ++pages_;

  if (!(page_params_ == page_params)) {
    page_params_ = page_params;
    write_page_header();
  } else if (pages_ > 1 && page_params_.style != 0) {
    // The 1110/1110P/1200P/1210 filters repeat the resolution and copies
    // commands in front of every further page.
    if (page_params_.style == 2 || page_params_.style == 3) {
      fprintf(out_, "\033&u%dD\033*t%dR", page_params_.resolution,
              page_params_.resolution);
    }
    fprintf(out_, "\033&l%dX", std::max(1, page_params_.num_copies));
  }

  // The 1200 dpi modes of styles 4-7 use mode 1032 (16-bit units).
  const bool words = page_params_.style >= 4 && page_params_.style <= 7
                     && page_params_.resolution == 1200;
  assert(!words || linesize % 2 == 0);
  auto absolute = [words](const std::vector<uint8_t> &l) {
    return words ? encode_line_words(l) : encode_line(l);
  };
  auto delta = [words](const std::vector<uint8_t> &l,
                       const std::vector<uint8_t> &r) {
    return words ? encode_line_words(l, r) : encode_line(l, r);
  };

  std::vector<uint8_t> line(linesize);
  std::vector<uint8_t> reference(linesize);
  block block;

  if (!nextline(line)) {
    return;
  }
  block.add_line(absolute(line));
  std::swap(line, reference);

  fputs(words ? "\033*b1032m" : "\033*b1030m", out_);

  // XXX brother driver uses 128 lines per band
  const int lines_per_band = 64;

  for (int i = 1; i < lines && nextline(line); ++i) {
    std::vector<uint8_t> encoded;
    if (i % lines_per_band == 0) {
      block.flush(out_);
      encoded = absolute(line);
    } else {
      encoded = delta(line, reference);
      if (!block.line_fits(encoded.size())) {
        block.flush(out_);
        encoded = absolute(line);
      }
    }
    block.add_line(std::move(encoded));
    std::swap(line, reference);
  }

  block.flush(out_);
  // The original rastertobrother1110/1110P/1200P/1210 filters end the page
  // with a form feed only.
  fputs(page_params_.style == 0 || page_params_.style >= 8 ? "1030M\f" : "\f",
        out_);
  fflush(out_);
}
