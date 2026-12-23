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

void job::begin_job() {
  for (int i = 0; i < 128; ++i) {
    putc(0, out_);
  }
  fprintf(out_, "\033%%-12345X@PJL\n");
  fprintf(out_, "@PJL JOB NAME=\"%s\"\n", job_name_.c_str());
}

void job::end_job() {
  fprintf(out_, "\033%%-12345X@PJL\n");
  fprintf(out_, "@PJL EOJ NAME=\"%s\"\n", job_name_.c_str());
  fprintf(out_, "\033%%-12345X\n");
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
void job::write_page_header() {
  const int style = page_params_.style;
  fprintf(out_, "\033%%-12345X@PJL\n");
  if (style == 0 || style == 1) {
    fprintf(out_, "@PJL SET RESOLUTION = %d\n", page_params_.resolution);
  }
  if (style == 0) {
    // The original driver sends FULL at every resolution; HALF is only
    // possible in 1200 dpi mode when page_speed is 0.
    fprintf(out_, "@PJL SET PAPERFEEDSPEED = %s\n",
            (page_params_.resolution == 1200 && !page_params_.page_speed)
                ? "HALF" : "FULL");
  } else if (style == 1 && page_params_.resolution == 1200) {
    fprintf(out_, "@PJL SET PAPERFEEDSPEED = FULL\n");
  }
  fprintf(out_, "@PJL SET ECONOMODE = %s\n",
          page_params_.economode ? "ON" : "OFF");
  fprintf(out_, "@PJL SET LESSPAPERCURL=%s\n",
          page_params_.less_paper_curl ? "ON" : "OFF");
  fprintf(out_, "@PJL SET FIXINTENSITYUP=%s\n",
          page_params_.fix_intensity_up ? "ON" : "OFF");
  if (style == 0) {
    fprintf(out_, "@PJL SET TRANSFERLEVELUP=%s\n",
            page_params_.transfer_level_up ? "ON" : "OFF");
    fprintf(out_, "@PJL SET SOURCETRAY = %s\n",
            page_params_.sourcetray.c_str());
  } else {
    fprintf(out_, "@PJL SET TRANSFERLEVELUP=ON\n");
    fprintf(out_, "@PJL TRANSFERLEVEL=0\n");
  }
  fprintf(out_, "@PJL SET MEDIATYPE = %s\n",
          page_params_.mediatype.c_str());
  if (page_params_.density_set) {
    fprintf(out_, "@PJL SET DENSITY = %d\n", page_params_.density_adjust);
    fprintf(out_, "@PJL SET DEVBIASADJUST = %d\n", page_params_.density_adjust);
  }
  if (style != 0) {
    fprintf(out_, "@PJL DEFAULT AUTOSLEEP = ON\n");
    fprintf(out_, "@PJL DEFAULT TIMEOUTSLEEP = 1\n");
    fprintf(out_, "@PJL SET AUTOSLEEP = ON\n");
    fprintf(out_, "@PJL SET TIMEOUTSLEEP = 1\n");
  }
  fprintf(out_, "@PJL SET ORIENTATION = PORTRAIT\n");
  if (style != 3) {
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
    begin_job();
  }
  ++pages_;

  if (!(page_params_ == page_params)) {
    page_params_ = page_params;
    write_page_header();
  } else if (pages_ > 1 && page_params_.style != 0) {
    // The 1110/1110P/1200P/1210 filters repeat the resolution and copies
    // commands in front of every further page.
    if (page_params_.style >= 2) {
      fprintf(out_, "\033&u%dD\033*t%dR", page_params_.resolution,
              page_params_.resolution);
    }
    fprintf(out_, "\033&l%dX", std::max(1, page_params_.num_copies));
  }

  std::vector<uint8_t> line(linesize);
  std::vector<uint8_t> reference(linesize);
  block block;

  if (!nextline(line)) {
    return;
  }
  block.add_line(encode_line(line));
  std::swap(line, reference);

  fputs("\033*b1030m", out_);

  // XXX brother driver uses 128 lines per band
  const int lines_per_band = 64;

  for (int i = 1; i < lines && nextline(line); ++i) {
    std::vector<uint8_t> encoded;
    if (i % lines_per_band == 0) {
      block.flush(out_);
      encoded = encode_line(line);
    } else {
      encoded = encode_line(line, reference);
      if (!block.line_fits(encoded.size())) {
        block.flush(out_);
        encoded = encode_line(line);
      }
    }
    block.add_line(std::move(encoded));
    std::swap(line, reference);
  }

  block.flush(out_);
  // The original rastertobrother1110/1110P/1200P/1210 filters end the page
  // with a form feed only.
  fputs(page_params_.style == 0 ? "1030M\f" : "\f", out_);
  fflush(out_);
}
