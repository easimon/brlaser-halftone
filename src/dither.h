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
#include <memory>
#include <string>
#include <vector>

// Abstract interface: convert one 8-bit grayscale raster line into the
// bit-packed 1-bit line that the Brother 1-bit path already consumes.
//
// The existing encoding (see line.h/line.cc) works on bit-packed data where
// a set bit means "toner" (black) and a clear bit means "no toner" (white).
// Any new dithering strategy only has to implement dither_line() to plug in:
// it receives one 8-bit gray level per pixel and must produce that same
// bit-packed representation. Keeping this one method stable is what makes the
// dithering strategy exchangeable.
class ditherer {
 public:
  virtual ~ditherer();

  // Convert a line of `gray` bytes (one 8-bit gray level per pixel) into a
  // bit-packed 1-bit line and store the result in `out`. On return, `out`
  // has size ceil(gray.size() / 8) bytes, most-significant-bit first (pixel 0
  // is the most significant bit of byte 0).
  virtual void dither_line(const std::vector<uint8_t> &gray,
                           std::vector<uint8_t> &out) = 0;

  // Construct a ditherer by strategy name. Supported so far: "threshold"
  // (hard threshold at 50%). Returns nullptr for an unknown strategy, which
  // the caller should treat as "8-bit input not supported".
  static std::unique_ptr<ditherer> make(const std::string &strategy);
};

#endif  // DITHER_H
