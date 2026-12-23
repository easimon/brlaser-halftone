// This file is part of the brlaser printer driver.
//
// Copyright 2020 Peter De Wachter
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

#include "lest.hpp"
#include "tempfile.h"
#include "../src/job.h"

const lest::test specification[] = {
  "An empty job produces no output",
  [] {
    tempfile f;
    {
      job j(f.file(), "name");
    }
    EXPECT(f.data().empty());
  },

  "A page with a different source tray gets its own page header",
  [] {
    tempfile f;
    page_params first = { };
    first.resolution = 600;
    first.sourcetray = "MANUAL";
    first.sourcetray_pcl = "\033&l2H";
    first.mediatype = "REGULAR";
    first.papersize = "A4";
    page_params rest = first;
    rest.sourcetray = "AUTO";
    rest.sourcetray_pcl = "\033&l7H";
    {
      job j(f.file(), "name");
      auto blank = [](std::vector<uint8_t> &) { return true; };
      j.encode_page(first, 1, 8, blank);
      j.encode_page(rest, 1, 8, blank);
      j.encode_page(rest, 1, 8, blank);
    }
    std::vector<uint8_t> d = f.data();
    std::string out(d.begin(), d.end());
    size_t manual = out.find("SOURCETRAY = MANUAL");
    size_t autosel = out.find("SOURCETRAY = AUTO");
    EXPECT(manual != std::string::npos);
    EXPECT(autosel != std::string::npos);
    EXPECT(manual < autosel);
    EXPECT(out.find("SOURCETRAY = AUTO", autosel + 1) == std::string::npos);
    size_t manual_pcl = out.find("\033&l2H");
    size_t auto_pcl = out.find("\033&l7H");
    EXPECT(manual_pcl != std::string::npos);
    EXPECT(auto_pcl != std::string::npos);
    EXPECT(manual_pcl < auto_pcl);
  },

  "Job styles write the header of the corresponding original filter",
  [] {
    auto header = [](int style, int resolution, int paper_pcl, bool papersize) {
      tempfile f;
      page_params p = { };
      p.resolution = resolution;
      p.style = style;
      p.paper_pcl = paper_pcl;
      p.sourcetray = "AUTO";
      p.sourcetray_pcl = "\033&l7H";
      p.mediatype = "REGULAR";
      p.papersize = papersize ? "A4" : "";
      p.num_copies = 1;
      {
        job j(f.file(), "name");
        j.encode_page(p, 1, 8, [](std::vector<uint8_t> &) { return true; });
      }
      std::vector<uint8_t> d = f.data();
      return std::string(d.begin(), d.end());
    };
    auto has = [](const std::string &s, const char *text) {
      return s.find(text) != std::string::npos;
    };
    // Style 0: as before.
    std::string s0 = header(0, 600, 0, true);
    EXPECT(has(s0, "@PJL SET RESOLUTION = 600\n@PJL SET PAPERFEEDSPEED = FULL\n"));
    EXPECT(has(s0, "@PJL SET SOURCETRAY = AUTO\n"));
    EXPECT(has(s0, "\033&l1X\033&u600D"));
    EXPECT(!has(s0, "AUTOSLEEP"));
    EXPECT(!has(s0, "DENSITY"));
    // Style 1 (1110, 1210): PAPERFEEDSPEED only at 1200 dpi, constant transfer
    // level and sleep lines, no resolution command in PCL, optional paper code.
    std::string s1 = header(1, 600, 0, true);
    EXPECT(has(s1, "@PJL SET RESOLUTION = 600\n@PJL SET ECONOMODE = OFF\n"));
    EXPECT(!has(s1, "PAPERFEEDSPEED"));
    EXPECT(!has(s1, "SOURCETRAY"));
    EXPECT(has(s1, "@PJL SET TRANSFERLEVELUP=ON\n@PJL TRANSFERLEVEL=0\n@PJL SET MEDIATYPE = REGULAR\n"
                   "@PJL DEFAULT AUTOSLEEP = ON\n@PJL DEFAULT TIMEOUTSLEEP = 1\n"
                   "@PJL SET AUTOSLEEP = ON\n@PJL SET TIMEOUTSLEEP = 1\n"
                   "@PJL SET ORIENTATION = PORTRAIT\n@PJL SET PAPER = A4\n"));
    EXPECT(has(s1, "\033E\033&l0S\033&l7H\033&l1X"));
    EXPECT(!has(s1, "&u"));
    EXPECT(header(1, 1200, 0, true).find("@PJL SET PAPERFEEDSPEED = FULL\n") != std::string::npos);
    EXPECT(has(header(1, 600, 1043, true), "\033&l0S\033&l1043A\033&l7H"));
    // Style 2 (1110P): no PJL resolution; ESC&u and ESC*t after the duplex command.
    std::string s2 = header(2, 600, 0, true);
    EXPECT(!has(s2, "SET RESOLUTION"));
    EXPECT(has(s2, "@PJL SET PAPER = A4\n"));
    EXPECT(has(s2, "\033&l0S\033&u600D\033*t600R\033&l7H\033&l1X"));
    // Style 3 (1200P): no PJL paper; the paper code goes into PCL.
    std::string s3 = header(3, 1200, 26, false);
    EXPECT(!has(s3, "SET PAPER"));
    EXPECT(has(s3, "@PJL SET ORIENTATION = PORTRAIT\n@PJL SET PAGEPROTECT = AUTO\n"));
    EXPECT(has(s3, "\033&l0S\033&l26A\033&u1200D\033*t1200R\033&l7H\033&l1X"));
  },

  "Family 12 styles repeat the resolution and copies commands per page",
  [] {
    auto two_pages = [](int style) {
      tempfile f;
      page_params p = { };
      p.resolution = 600;
      p.style = style;
      p.sourcetray_pcl = "\033&l7H";
      p.mediatype = "REGULAR";
      p.papersize = "A4";
      p.num_copies = 1;
      {
        job j(f.file(), "name");
        for (int i = 0; i < 2; ++i) {
          j.encode_page(p, 1, 8, [](std::vector<uint8_t> &) { return true; });
        }
      }
      std::vector<uint8_t> d = f.data();
      return std::string(d.begin(), d.end());
    };
    auto has = [](const std::string &s, const char *text) {
      return s.find(text) != std::string::npos;
    };
    EXPECT(has(two_pages(1), "\f\033&l1X\033*b1030m"));
    EXPECT(!has(two_pages(1), "&u"));
    EXPECT(has(two_pages(2), "\f\033&u600D\033*t600R\033&l1X\033*b1030m"));
    EXPECT(!has(two_pages(0), "\f\033&l1X"));
  },

  "Density lines are sent only when a density is set",
  [] {
    auto out = [](bool set, int value) {
      tempfile f;
      page_params p = { };
      p.resolution = 600;
      p.sourcetray = "AUTO";
      p.sourcetray_pcl = "\033&l7H";
      p.mediatype = "REGULAR";
      p.papersize = "A4";
      p.density_set = set;
      p.density_adjust = value;
      {
        job j(f.file(), "name");
        j.encode_page(p, 1, 8, [](std::vector<uint8_t> &) { return true; });
      }
      std::vector<uint8_t> d = f.data();
      return std::string(d.begin(), d.end());
    };
    EXPECT(out(false, 0).find("DENSITY") == std::string::npos);
    EXPECT(out(true, 0).find("@PJL SET DENSITY = 0\n@PJL SET DEVBIASADJUST = 0\n") != std::string::npos);
    EXPECT(out(true, -6).find("@PJL SET DENSITY = -6\n@PJL SET DEVBIASADJUST = -6\n") != std::string::npos);
  },

  "Duplex binding is sent as the original driver does",
  [] {
    auto binding = [](bool duplex, bool tumble) {
      tempfile f;
      page_params p = { };
      p.resolution = 600;
      p.sourcetray = "AUTO";
      p.sourcetray_pcl = "\033&l7H";
      p.mediatype = "REGULAR";
      p.papersize = "A4";
      p.duplex = duplex;
      p.tumble = tumble;
      {
        job j(f.file(), "name");
        j.encode_page(p, 1, 8, [](std::vector<uint8_t> &) { return true; });
      }
      std::vector<uint8_t> d = f.data();
      return std::string(d.begin(), d.end());
    };
    EXPECT(binding(false, false).find("\033E\033&l0S") != std::string::npos);
    EXPECT(binding(true, false).find("\033E\033&l1S") != std::string::npos);
    EXPECT(binding(true, true).find("\033E\033&l2S") != std::string::npos);
  },
};

int main() {
  return lest::run(specification);
}
