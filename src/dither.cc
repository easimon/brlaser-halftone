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

#include "dither.h"
#include <cstdlib>

ditherer::~ditherer() {
}

namespace {

// The simplest possible ditherer: hard threshold each gray level at a fixed
// value. Gray >= threshold is treated as black (toner, bit set); gray <
// threshold as white (no toner, bit clear). With the default threshold of 128
// this yields roughly 50% coverage for a mid-gray image.
//
// It exists as a stand-in so that the 8-bit path and the ditherer interface
// are exercised end-to-end; real strategies (FSD, ordered, error-diffusion)
// can be swapped in for it without touching the rest of the driver.
class threshold_ditherer : public ditherer {
 public:
  void dither_line(const std::vector<uint8_t> &gray,
                   std::vector<uint8_t> &out) override {
    const int threshold = 128;  // hard threshold at 50% intensity
    const int width = static_cast<int>(gray.size());
    const int bytes = (width + 7) / 8;
    out.assign(bytes, 0);
    for (int x = 0; x < width; ++x) {
      if (gray[x] >= threshold) {
        const int byte = x / 8;
        const int bit = 7 - (x % 8);  // most-significant-bit first
        out[byte] |= static_cast<uint8_t>(1 << bit);
      }
    }
  }
};

}  // namespace

std::unique_ptr<ditherer> ditherer::make(const std::string &strategy) {
  if (strategy == "threshold") {
    return std::unique_ptr<ditherer>(new threshold_ditherer());
  }
  return nullptr;
}
