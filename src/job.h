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

#ifndef JOB_H
#define JOB_H

#include <stdint.h>
#include <stdio.h>
#include <string>
#include <functional>
#include <vector>

struct page_params {
  int num_copies;
  int resolution;
  int page_speed;
  bool duplex;
  bool tumble;
  bool economode;
  bool less_paper_curl;
  bool fix_intensity_up;
  bool transfer_level_up;
  int density_adjust;
  // True when the PPD offers a density option and a value is chosen; the
  // original filters send the density lines only then.
  bool density_set;
  // Job style, see write_page_header: 0 is the style of the
  // rastertobrother2130 family, 1-3 those of rastertobrother1110/1210, 1110P
  // and 1200P, 4-7 those of rastertobrother2290, 2300, 5000 and 5450, 8-12 those of rastertobrother2140,
  // 2030, 1030, 5240 and 5340.
  int style;
  // True 1200 dpi (not HQ 1200); only styles 4-7.
  bool true_1200;
  // Styles 4-7: QUIETMODE, AVOIDMAILBOXFULL, the constant sleep lines of
  // models without a Sleep Time option, and the PJL OUTBIN name.
  bool quiet_mode;
  bool avoid_mailbox_full;
  // Style 6: send AVOIDMAILBOXFULL at all (only models with that option).
  bool mailbox_line;
  bool autosleep;
  std::string outbin;
  // Style 10: the older models (RAS1200MODE = ON at 1200 dpi, the others TRUE).
  bool older_model;
  // PCL paper size code (ESC&l<n>A) sent by some styles, 0 for none.
  int paper_pcl;
  std::string sourcetray;
  std::string sourcetray_pcl;
  std::string mediatype;
  std::string papersize;

  bool operator==(const page_params &o) const {
    return num_copies == o.num_copies
      && resolution == o.resolution
      && page_speed == o.page_speed
      && duplex == o.duplex
      && tumble == o.tumble
      && economode == o.economode
      && less_paper_curl == o.less_paper_curl
      && fix_intensity_up == o.fix_intensity_up
      && transfer_level_up == o.transfer_level_up
      && density_adjust == o.density_adjust
      && density_set == o.density_set
      && style == o.style
      && true_1200 == o.true_1200
      && quiet_mode == o.quiet_mode
      && avoid_mailbox_full == o.avoid_mailbox_full
      && mailbox_line == o.mailbox_line
      && autosleep == o.autosleep
      && outbin == o.outbin
      && older_model == o.older_model
      && paper_pcl == o.paper_pcl
      && sourcetray == o.sourcetray
      && sourcetray_pcl == o.sourcetray_pcl
      && mediatype == o.mediatype
      && papersize == o.papersize;
  }
};

class job {
 public:
  // A callable that fills one packed 1-bit line into `buf` and returns false
  // if the job was interrupted. A plain function pointer (see next_line in
  // main.cc, the 1-bit path) converts implicitly; an 8-bit job passes a
  // stateful lambda that dithers each line first.
  typedef std::function<bool(std::vector<uint8_t> &buf)> nextline_fn;

  explicit job(FILE *out, const std::string &job_name);
  ~job();

  void encode_page(const page_params &params,
                   int lines,
                   int linesize,
                   nextline_fn nextline);

  int pages() const {
    return pages_;
  }

 private:
  void begin_job(int style);
  void end_job();
  void write_page_header();
  void write_legacy_header();

  FILE *out_;
  std::string job_name_;
  page_params page_params_;
  int pages_;
};

#endif  // JOB_H
