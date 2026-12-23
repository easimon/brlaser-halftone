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
  static std::unique_ptr<ditherer> from_tile(const std::array<uint8_t, 32 * 32> &tile);

  // Input is ink density (0 white, 255 black); output is packed MSB-first.
  // The tile starts at the first raster pixel, so padding added around the
  // raster (left_pad columns, top_pad rows) does not shift the pattern.
  // `row_divisor` lines share one tile row; 2 gives the tables that are
  // indexed by 300 dpi rows while the output has 600 dpi rows. top_pad must
  // then be a multiple of it.
  void start_page(unsigned left_pad = 0, unsigned top_pad = 0,
                  unsigned row_divisor = 1);
  void dither_line(const std::vector<uint8_t> &gray,
                   std::vector<uint8_t> &out);
  // Like dither_line, but a pixel is also black where `force` is non-zero,
  // whatever its density and threshold.
  void dither_line(const std::vector<uint8_t> &gray,
                   const std::vector<uint8_t> &force,
                   std::vector<uint8_t> &out);

 private:
  ditherer() : row_(0), column_(0), divisor_(1), lines_in_row_(0) {}
  std::array<uint8_t, 32 * 32> tile_;
  unsigned row_;
  unsigned column_;
  unsigned divisor_;
  unsigned lines_in_row_;
};

#endif  // DITHER_H
