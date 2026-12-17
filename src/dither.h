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

#ifndef DITHER_H
#define DITHER_H

#include <stdint.h>
#include <array>
#include <memory>
#include <string>
#include <vector>

class ditherer {
 public:
  // Load a 32x32 threshold tile; errors include the filename.
  static std::unique_ptr<ditherer> load(const std::string &path,
                                        std::string &error);

  // Input is ink density (0 white, 255 black); output is packed MSB-first.
  void start_page();
  void dither_line(const std::vector<uint8_t> &gray,
                   std::vector<uint8_t> &out);

 private:
  ditherer() : row_(0) {}
  std::array<uint8_t, 32 * 32> tile_;
  unsigned row_;
};

#endif  // DITHER_H
