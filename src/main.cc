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

#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <cups/cups.h>
#include <cups/raster.h>
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <array>
#include <map>
#include "config.h"
#include "job.h"
#include "dither.h"
#include "debug.h"

#ifndef O_BINARY
#define O_BINARY 0
#endif


namespace {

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

bool parse_blue_noise_gamma(const char *text, unsigned &gamma) {
  if (!*text) return false;
  unsigned value = 0;
  for (const char *p = text; *p; ++p) {
    if (*p < '0' || *p > '9') return false;
    value = value * 10 + (*p - '0');
    if (value > 1000) return false;
  }
  if (value == 0) return false;
  gamma = value;
  return true;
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

page_params build_page_params(const cups_page_header2_t &header) {
  static const std::array<std::string, 6> sources = {{
    "AUTO", "T1", "T2", "T3", "MP", "MANUAL"
  }};
  static const std::map<std::string, std::string> sizes = {
    { "A4", "A4" },
    { "A5", "A5" },
    { "A6", "A6" },
    { "B5", "B5" },
    { "B6", "B6" },
    { "EnvC5", "C5" },
    { "EnvMonarch", "MONARCH" },
    { "EnvPRC5", "DL" },
    { "EnvDL", "DL" },
    { "Executive", "EXECUTIVE" },
    { "Legal", "LEGAL" },
    { "Letter", "LETTER" }
  };

  page_params p = { };
  p.num_copies = header.NumCopies;
  p.resolution = header.HWResolution[0];
  p.page_speed = header.cupsInteger[12];
  p.ras1200 = (p.resolution == 1200 && p.page_speed == 2);
  p.economode = header.cupsInteger[10];
  p.density_adjust = (header.cupsInteger[11] - 100);
  p.mediatype = header.MediaType;
  p.duplex = header.Duplex;
  p.tumble = header.Tumble;

  if (header.MediaPosition < sources.size())
    p.sourcetray = sources[header.MediaPosition];
  else
    p.sourcetray = sources[0];

  auto size_it = sizes.find(header.cupsPageSizeName);
  if (size_it != sizes.end())
    p.papersize = size_it->second;
  else
    p.papersize = "A4";

  return p;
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
  const char *job_options = argv[5];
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

    // The ditherer lives across pages; start_page() resets its state.
    std::unique_ptr<ditherer> dither;
    std::string active_strategy;
    unsigned active_gamma = 0;
    ditherer::blue_noise_profile active_profile = ditherer::blue_noise_profile::gamma;

    // The strategy can be selected through the brlaserDither job option.
    cups_option_t *options = nullptr;
    const int num_options = cupsParseOptions(job_options, 0, &options);
    const char *strategy_opt = cupsGetOption("brlaserDither", num_options, options);
    const char *gamma_opt = cupsGetOption("brlaserBlueNoiseGamma", num_options, options);
    const char *profile_opt = cupsGetOption("brlaserBlueNoiseProfile", num_options, options);

    while (!interrupted && cupsRasterReadHeader2(ras, &header)) {
      // Dither 8-bit grayscale to the packed 1-bit form used by the encoder;
      // retain the existing 1-bit input path.
      const bool is_8bit = (header.cupsBitsPerPixel == 8
                            && header.cupsBitsPerColor == 8
                            && header.cupsNumColors == 1
                            && (header.cupsColorSpace == CUPS_CSPACE_W
                                || header.cupsColorSpace == CUPS_CSPACE_K));

      if (is_8bit) {
        // The PPD stores the choice in the raster header so a queue's
        // configured default also works when omitted from job options.
        std::string strategy;
        if (strategy_opt) {
          strategy = strategy_opt;
        } else if (header.cupsInteger[13] == 0) {
          strategy = "blue-noise";
        } else if (header.cupsInteger[13] == 1) {
          strategy = "threshold";
        } else {
          fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid dithering "
                          "selection in raster header: %u.\n",
                  job.pages() + 1, header.cupsInteger[13]);
          dump_page_header(header);
          return 1;
        }
        unsigned gamma = ditherer::default_blue_noise_gamma;
        ditherer::blue_noise_profile profile = ditherer::blue_noise_profile::gamma;
        if (strategy == "blue-noise") {
          if (profile_opt) {
            const std::string selection(profile_opt);
            if (selection == "dcp7055w") {
              profile = ditherer::blue_noise_profile::dcp7055w;
            } else if (selection != "gamma") {
              fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid blue-noise "
                              "profile: %s.\n", job.pages() + 1, profile_opt);
              return 1;
            }
          } else if (header.cupsInteger[15] == 1) {
            profile = ditherer::blue_noise_profile::dcp7055w;
          } else if (header.cupsInteger[15] != 0) {
            fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid blue-noise "
                            "profile in raster header: %u.\n",
                    job.pages() + 1, header.cupsInteger[15]);
            return 1;
          }
        }
        if (strategy == "blue-noise" && profile == ditherer::blue_noise_profile::gamma) {
          if (gamma_opt) {
            if (!parse_blue_noise_gamma(gamma_opt, gamma)) {
              fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid blue-noise "
                              "tone correction: %s.\n", job.pages() + 1, gamma_opt);
              return 1;
            }
          } else if (header.cupsInteger[14] != 0) {
            gamma = header.cupsInteger[14];
            if (gamma > 1000) {
              fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid blue-noise "
                              "tone correction in raster header: %u.\n",
                      job.pages() + 1, gamma);
              return 1;
            }
          }
        }
        if (!dither || strategy != active_strategy || gamma != active_gamma ||
            profile != active_profile) {
          dither = ditherer::make(strategy, gamma, profile);
          if (!dither) {
            fprintf(stderr, "ERROR: " PACKAGE ": Page %d: Invalid dithering "
                            "option (brlaserDither=%s).\n",
                    job.pages() + 1, strategy.c_str());
            dump_page_header(header);
            return 1;
          }
          active_strategy = strategy;
          active_gamma = gamma;
          active_profile = profile;
        }
      }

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
      if (job.pages() == 0) {
        fprintf(stderr, "DEBUG: " PACKAGE ": Page header of first page\n");
        dump_page_header(header);
      }

      int linesize;
      job::nextline_fn nextline;
      if (is_8bit) {
        // The reader dithers each 8-bit line into the packed 1-bit form
        // before it reaches the encoder. Any padding bytes after cupsWidth
        // are read but ignored.
        const int width = header.cupsWidth;
        const int bytes_per_line = header.cupsBytesPerLine;
        const bool invert = (header.cupsColorSpace == CUPS_CSPACE_W);
        linesize = (width + 7) / 8;
        dither->start_page(width);

        std::vector<uint8_t> raw(bytes_per_line);
        std::vector<uint8_t> gray(width);
        nextline = [&dither, raw, gray, width, invert](
            std::vector<uint8_t> &buf) mutable -> bool {
          if (interrupted
              || cupsRasterReadPixels(ras, raw.data(), raw.size()) != raw.size()) {
            return false;
          }
          // The ditherer expects ink density, 255 = black. CUPS_CSPACE_W is
          // luminance, so invert it; CUPS_CSPACE_K already matches.
          for (int x = 0; x < width; ++x) {
            gray[x] = invert ? 255 - raw[x] : raw[x];
          }
          dither->dither_line(gray, buf);
          return true;
        };
      } else {
        linesize = header.cupsBytesPerLine;
        nextline = next_line;
      }

      job.encode_page(build_page_params(header), header.cupsHeight, linesize, nextline);
      fprintf(stderr, "PAGE: %d %d\n", job.pages(), header.NumCopies);
    }
    cupsFreeOptions(num_options, options);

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
