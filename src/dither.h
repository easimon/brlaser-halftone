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

// Abstract interface: convert 8-bit grayscale raster lines into the
// bit-packed 1-bit lines that the Brother 1-bit path already consumes.
//
// Input is "ink density": 0 = no toner (white), 255 = full toner (black).
// The caller is responsible for mapping the CUPS color space to that
// convention (CUPS_CSPACE_K already matches; CUPS_CSPACE_W must be inverted).
//
// Output is bit-packed, most-significant-bit first, where a set bit means
// "toner" (see line.h/line.cc).
//
// A ditherer instance is used for one page at a time: the caller invokes
// start_page() before the first line of every page and then dither_line()
// once per line, top to bottom. Stateful strategies (error diffusion,
// ordered dithering that needs the row index) keep their state between
// dither_line() calls and reset it in start_page().
class ditherer {
 public:
  enum { default_blue_noise_gamma = 180 };
  enum class blue_noise_profile { gamma, dcp7055w };

  virtual ~ditherer();

  // Begin a new page whose lines are `width` pixels wide.
  virtual void start_page(int width) {}

  // Convert one line of `gray` (one density byte per pixel) into a
  // bit-packed line in `out`, which is resized to ceil(gray.size() / 8)
  // bytes. Padding bits in the last byte are zero.
  virtual void dither_line(const std::vector<uint8_t> &gray,
                           std::vector<uint8_t> &out) = 0;

  // "blue-noise" uses a pre-generated, tileable 256x256 threshold mask and
  // applies either a density power curve (gamma in hundredths, 100 = neutral)
  // or the experimental DCP-7055W profile, which ignores gamma.
  // "threshold" uses a fixed 50% threshold: density >= 128 prints black.
  // Returns nullptr for an unknown strategy or an invalid blue-noise gamma
  // (valid values are 1 to 1000 when using the gamma profile).
  static std::unique_ptr<ditherer> make(
      const std::string &strategy,
      unsigned blue_noise_gamma = default_blue_noise_gamma,
      blue_noise_profile profile = blue_noise_profile::gamma);
};

#endif  // DITHER_H
