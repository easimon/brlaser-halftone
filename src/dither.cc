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
#include "blue_noise_mask.h"
#include <array>
#include <cmath>

ditherer::~ditherer() {
}

namespace {

// The simplest possible ditherer: hard threshold each density value at a
// fixed level. Density >= 128 is black (toner, bit set); below it is
// white (bit clear).
//
// It exists as a stand-in so that the 8-bit path and the ditherer interface
// are exercised end-to-end; real strategies can be added in make() without
// touching the rest of the driver.
class threshold_ditherer : public ditherer {
 public:
  void dither_line(const std::vector<uint8_t> &gray,
                   std::vector<uint8_t> &out) override {
    const size_t width = gray.size();
    out.assign((width + 7) / 8, 0);
    for (size_t x = 0; x < width; ++x) {
      if (gray[x] >= 128) {
        out[x / 8] |= static_cast<uint8_t>(0x80 >> (x % 8));
      }
    }
  }
};

class blue_noise_ditherer : public ditherer {
 public:
  blue_noise_ditherer(unsigned gamma, blue_noise_profile profile) : row_(0) {
    if (profile == blue_noise_profile::dcp7055w) {
      // Invert the monotonicized 600-dpi DCP-7055W print/scan response for
      // scan-brightness ramps between the white, 50%, and black patches.
      // Input knots are the measured PDF-gray raster densities; the 50% knot
      // keeps its gamma-2.0 coverage. Scan values are not colorimetric.
      const int input[] = {
        0, 16, 32, 47, 62, 77, 92, 106, 120, 134, 147,
        160, 172, 184, 195, 206, 217, 226, 235, 243, 255
      };
      const int output[] = {
        0, 59, 63, 67, 70, 73, 75, 78, 80, 83, 85,
        89, 93, 96, 100, 105, 110, 114, 125, 153, 255
      };
      size_t next = 1;
      for (int i = 0; i < 256; ++i) {
        while (i > input[next]) ++next;
        const int span = input[next] - input[next - 1];
        tone_[i] = static_cast<uint8_t>(
            output[next - 1] + ((i - input[next - 1]) *
                (output[next] - output[next - 1]) + span / 2) / span);
      }
    } else {
      for (int i = 0; i < 256; ++i) {
        tone_[i] = static_cast<uint8_t>(
            std::lround(255 * std::pow(i / 255.0, gamma / 100.0)));
      }
    }
  }

  void start_page(int width) override {
    row_ = 0;
  }

  void dither_line(const std::vector<uint8_t> &gray,
                   std::vector<uint8_t> &out) override {
    out.assign((gray.size() + 7) / 8, 0);
    for (size_t x = 0; x < gray.size(); ++x) {
      const int rank = blue_noise_mask[row_ * blue_noise_mask_size +
                                       x % blue_noise_mask_size];
      if (static_cast<unsigned>(tone_[gray[x]]) * blue_noise_mask_size *
              blue_noise_mask_size >
          static_cast<unsigned>(rank) * 255) {
        out[x / 8] |= static_cast<uint8_t>(0x80 >> (x % 8));
      }
    }
    row_ = (row_ + 1) % blue_noise_mask_size;
  }

 private:
  std::array<uint8_t, 256> tone_;
  int row_;
};

}  // namespace

std::unique_ptr<ditherer> ditherer::make(const std::string &strategy,
                                         unsigned blue_noise_gamma,
                                         blue_noise_profile profile) {
  if (strategy == "blue-noise") {
    if ((profile != blue_noise_profile::gamma &&
         profile != blue_noise_profile::dcp7055w) ||
        (profile == blue_noise_profile::gamma &&
         (blue_noise_gamma == 0 || blue_noise_gamma > 1000))) {
      return nullptr;
    }
    return std::unique_ptr<ditherer>(
        new blue_noise_ditherer(blue_noise_gamma, profile));
  }
  if (strategy == "threshold") {
    return std::unique_ptr<ditherer>(new threshold_ditherer());
  }
  return nullptr;
}
