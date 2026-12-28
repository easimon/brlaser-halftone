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

  "Job styles 4 to 7 write the headers of the 2290, 2300, 5000 and 5450 filters",
  [] {
    auto header = [](int style, int resolution, bool true_1200,
                     const std::function<void(page_params &)> &tweak) {
      tempfile f;
      page_params p = { };
      p.resolution = resolution;
      p.style = style;
      p.true_1200 = true_1200;
      p.paper_pcl = style == 4 || style == 6 ? 26 : 0;
      p.sourcetray = "AUTO";
      p.sourcetray_pcl = "\033&l7H";
      p.mediatype = "REGULAR";
      p.papersize = "A4";
      p.outbin = "AUTO";
      p.num_copies = 1;
      tweak(p);
      {
        job j(f.file(), "name");
        j.encode_page(p, 1, resolution == 1200 ? 8 : 4,
                      [](std::vector<uint8_t> &) { return true; });
      }
      std::vector<uint8_t> d = f.data();
      return std::string(d.begin(), d.end());
    };
    auto none = [](page_params &) { };
    auto has = [](const std::string &s, const char *text) {
      return s.find(text) != std::string::npos;
    };
    // 2290: resolution names, constant transfer level, MEDIATYPECHECK OFF,
    // OUTBIN, no PJL PAPER; ESC&u ESC*t then the paper code.
    std::string s4 = header(4, 600, false, none);
    EXPECT(has(s4, "@PJL SET RESOLUTION = 600\n@PJL SET ECONOMODE = OFF\n"
                   "@PJL SET LESSPAPERCURL=OFF\n@PJL SET FIXINTENSITYUP=OFF\n"
                   "@PJL SET TRANSFERLEVELUP=ON\n@PJL TRANSFERLEVEL=0\n"
                   "@PJL SET MEDIATYPECHECK = OFF\n@PJL SET MEDIATYPE = REGULAR\n"
                   "@PJL SET OUTBIN = AUTO\n@PJL SET ORIENTATION = PORTRAIT\n"
                   "@PJL SET PAGEPROTECT = AUTO\n"));
    EXPECT(!has(s4, "SET PAPER ="));
    EXPECT(!has(s4, "AUTOSLEEP"));
    EXPECT(has(s4, "\033E\033&l0S\033&u600D\033*t600R\033&l26A\033&l7H\033&l1X\033*b1030m"));
    EXPECT(has(header(4, 600, false, [](page_params &p) { p.quiet_mode = true; }),
               "@PJL SET ECONOMODE = OFF\n@PJL SET QUIETMODE = ON\n@PJL SET LESSPAPERCURL=OFF\n"));
    EXPECT(has(header(4, 600, false, [](page_params &p) { p.autosleep = true; }),
               "@PJL SET MEDIATYPE = REGULAR\n@PJL DEFAULT AUTOSLEEP = ON\n"
               "@PJL DEFAULT TIMEOUTSLEEP = 1\n@PJL SET AUTOSLEEP = ON\n"
               "@PJL SET TIMEOUTSLEEP = 1\n@PJL SET OUTBIN"));
    // The 1200 dpi modes use mode 1032 and the names HQ1200 / TR1200.
    std::string hq = header(4, 1200, false, none);
    EXPECT(has(hq, "@PJL SET RESOLUTION = HQ1200\n@PJL SET PAPERFEEDSPEED = FULL\n"));
    EXPECT(has(hq, "\033*b1032m"));
    EXPECT(has(header(4, 1200, true, none), "@PJL SET RESOLUTION = TR1200\n"));
    // 2300: numeric resolution, PJL PAPER, nothing extra in PCL.
    std::string s5 = header(5, 1200, false, none);
    EXPECT(has(s5, "@PJL SET RESOLUTION = 1200\n@PJL SET PAPERFEEDSPEED = FULL\n"));
    EXPECT(has(s5, "@PJL SET ORIENTATION = PORTRAIT\n@PJL SET PAPER = A4\n"));
    EXPECT(has(s5, "\033E\033&l0S\033&l7H\033&l1X\033*b1032m"));
    EXPECT(!has(s5, "MEDIATYPECHECK"));
    // 5000: MEDIATYPECHECK ON, mailbox and output bin, ESC&l26A only.
    std::string s6 = header(6, 600, false, [](page_params &p) {
      p.mailbox_line = true;
      p.avoid_mailbox_full = true;
      p.outbin = "OPTIONALOUTPUTBIN2";
    });
    EXPECT(has(s6, "@PJL SET MEDIATYPECHECK = ON\n@PJL SET MEDIATYPE = REGULAR\n"
                   "@PJL SET AVOIDMAILBOXFULL = ON\n@PJL SET OUTBIN = OPTIONALOUTPUTBIN2\n"));
    EXPECT(!has(header(6, 600, false, none), "AVOIDMAILBOXFULL"));
    EXPECT(has(s6, "\033E\033&l0S\033&l26A\033&l7H\033&l1X"));
    EXPECT(!has(s6, "&u600D"));
    // 5450: PAPERFEEDSPEED at every resolution, HALF at true 1200 dpi, the
    // transfer level follows "Reduce Ghosting", PJL PAPER.
    std::string s7 = header(7, 600, false, none);
    EXPECT(has(s7, "@PJL SET RESOLUTION = 600\n@PJL SET PAPERFEEDSPEED = FULL\n"
                   "@PJL SET ECONOMODE = OFF\n@PJL SET LESSPAPERCURL=OFF\n"
                   "@PJL SET FIXINTENSITYUP=OFF\n@PJL SET TRANSFERLEVELUP=OFF\n"
                   "@PJL SET MEDIATYPE = REGULAR\n"));
    EXPECT(!has(s7, "TRANSFERLEVEL=0"));
    EXPECT(has(header(7, 1200, true, none), "@PJL SET PAPERFEEDSPEED = HALF\n"));
    EXPECT(has(header(7, 600, false, [](page_params &p) { p.transfer_level_up = true; }),
               "@PJL SET TRANSFERLEVELUP=ON\n@PJL SET MEDIATYPE"));
  },

  "Job style 8 writes the header of the 2140 filter",
  [] {
    auto output = [](int resolution, int pages,
                     const std::function<void(page_params &)> &tweak) {
      tempfile f;
      page_params p = { };
      p.resolution = resolution;
      p.style = 8;
      p.sourcetray = "T1";
      p.sourcetray_pcl = "\033&l1h1001H";
      p.mediatype = "REGULAR";
      p.papersize = "A4";
      p.num_copies = 1;
      tweak(p);
      {
        job j(f.file(), "name");
        for (int i = 0; i < pages; ++i) {
          j.encode_page(p, 1, 4, [](std::vector<uint8_t> &) { return true; });
        }
      }
      std::vector<uint8_t> d = f.data();
      return std::string(d.begin(), d.end());
    };
    auto none = [](page_params &) { };
    auto has = [](const std::string &s, const char *text) {
      return s.find(text) != std::string::npos;
    };
    std::string s600 = output(600, 2, none);
    EXPECT(has(s600, "@PJL SET RAS1200MODE = OFF\n@PJL SET RESOLUTION = 600\n"
                     "@PJL SET ECONOMODE = OFF\n@PJL SET LESSPAPERCURL=OFF\n"
                     "@PJL SET FIXINTENSITYUP=OFF\n@PJL SET MEDIATYPE=REGULAR\n"
                     "@PJL SET ORIENTATION = PORTRAIT\n@PJL SET PAPER = A4\n"
                     "@PJL SET PAGEPROTECT = AUTO\n@PJL ENTER LANGUAGE = PCL\n"
                     "\033E\033&l1h1001H\033&l1X\033*b1030m"));
    EXPECT(!has(s600, "TRANSFERLEVEL") && !has(s600, "AUTOSLEEP")
           && !has(s600, "&l0S"));
    // Every page ends with 1030M and a form feed; the second one starts with
    // the copies command.
    EXPECT(has(s600, "1030M\f\033&l1X\033*b1030m"));
    EXPECT(has(output(1200, 1, none), "@PJL SET RAS1200MODE = TRUE\n"
                                      "@PJL SET ECONOMODE = OFF\n"));
    EXPECT(!has(output(1200, 1, none), "SET RESOLUTION"));
    EXPECT(has(output(300, 1, [](page_params &p) {
                 p.economode = true;
                 p.less_paper_curl = true;
                 p.fix_intensity_up = true;
               }),
               "@PJL SET ECONOMODE = ON\n@PJL SET LESSPAPERCURL=ON\n"
               "@PJL SET FIXINTENSITYUP=ON\n"));
  },

  "Job styles 9 to 12 write the headers of the 2030, 1030, 5240 and 5340 filters",
  [] {
    auto output = [](int style, int resolution, bool true_1200,
                     const std::function<void(page_params &)> &tweak) {
      tempfile f;
      page_params p = { };
      p.resolution = resolution;
      p.style = style;
      p.true_1200 = true_1200;
      p.sourcetray = "T1";
      p.sourcetray_pcl = "\033&l1h1001H";
      p.mediatype = "REGULAR";
      p.papersize = "A4";
      p.num_copies = 1;
      tweak(p);
      {
        job j(f.file(), "name");
        j.encode_page(p, 1, 4, [](std::vector<uint8_t> &) { return true; });
      }
      std::vector<uint8_t> d = f.data();
      return std::string(d.begin(), d.end());
    };
    auto none = [](page_params &) { };
    auto has = [](const std::string &s, const char *text) {
      return s.find(text) != std::string::npos;
    };
    // 2030: no job name, MEDIATYPE with spaces, the manual tray twice.
    std::string s9 = output(9, 600, false, none);
    EXPECT(s9.compare(0, 14, "\033%-12345X@PJL\n") == 0);
    EXPECT(has(s9, "@PJL SET RAS1200MODE = OFF\n@PJL SET RESOLUTION = 600\n"
                   "@PJL SET ECONOMODE = OFF\n@PJL SET MEDIATYPE = REGULAR\n"));
    EXPECT(!has(s9, "JOB NAME") && !has(s9, "EOJ") && !has(s9, "LESSPAPERCURL"));
    EXPECT(s9.size() > 9 && s9.compare(s9.size() - 9, 9, "\033%-12345X") == 0);
    EXPECT(has(output(9, 600, false, [](page_params &p) {
                 p.sourcetray = "MANUAL";
                 p.sourcetray_pcl = "\033&l2H";
               }), "\033E\033&l2H\033&l2H\033&l1X"));
    EXPECT(has(output(9, 1200, false, none), "RAS1200MODE = TRUE\n@PJL SET ECONOMODE"));
    // 1030: RAS1200MODE = ON at 1200 dpi.
    std::string s10 = output(10, 1200, false, [](page_params &p) { p.older_model = true; });
    EXPECT(has(s10, "@PJL SET RAS1200MODE = ON\n@PJL SET ECONOMODE"));
    EXPECT(has(output(10, 1200, false, none), "@PJL SET RAS1200MODE = TRUE\n@PJL SET ECONOMODE"));
    EXPECT(!has(s10, "JOB NAME"));
    // 5240: RESOLUTION and PAPERFEEDSPEED at every resolution.
    std::string s11 = output(11, 1200, true, none);
    EXPECT(has(s11, "@PJL SET RESOLUTION = 1200\n@PJL SET PAPERFEEDSPEED = HALF\n"
                    "@PJL SET ECONOMODE = OFF\n@PJL SET MEDIATYPE = REGULAR\n"));
    EXPECT(!has(s11, "RAS1200MODE") && has(s11, "JOB NAME"));
    EXPECT(has(output(11, 1200, false, none), "PAPERFEEDSPEED = FULL"));
    // 5340: also the curl and fixing lines.
    EXPECT(has(output(12, 600, false, none),
               "@PJL SET PAPERFEEDSPEED = FULL\n@PJL SET ECONOMODE = OFF\n"
               "@PJL SET LESSPAPERCURL=OFF\n@PJL SET FIXINTENSITYUP=OFF\n"
               "@PJL SET MEDIATYPE=REGULAR\n"));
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
    // Styles 4-7 repeat only the copies command.
    EXPECT(has(two_pages(4), "\f\033&l1X\033*b1030m"));
    EXPECT(!has(two_pages(4), "\f\033&u"));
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
