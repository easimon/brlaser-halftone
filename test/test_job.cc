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
