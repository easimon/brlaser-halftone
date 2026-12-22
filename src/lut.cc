// This file is part of the brlaser printer driver.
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

#include "lut.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

const double pi = 3.14159265358979323846;

struct point {
  long score;
  unsigned tie;
  unsigned index;
};

lut::tile clustered_screen(unsigned size, unsigned period, unsigned phase_u,
                           unsigned phase_v, double weight, double harmonic,
                           int harmonic_sign, bool text, bool checker) {
  // Rank an independently generated clustered screen, then apply a tone curve.
  std::vector<point> points;
  for (unsigned y = 0; y < size; ++y) {
    for (unsigned x = 0; x < size; ++x) {
      long score;
      if (checker) {
        score = ((x + y + phase_u) % 2 ? 2 : -2)
              + ((y + phase_v) % 2 ? 1 : -1);
      } else {
        const unsigned u = (x + y + phase_u) % period;
        const unsigned v = (x + period - y % period + phase_v) % period;
        const unsigned h = static_cast<unsigned>(
            (static_cast<int>(u + period) + harmonic_sign * static_cast<int>(v))
            % static_cast<int>(period));
        const double value = std::cos(2 * pi * u / period)
                           + weight * std::cos(2 * pi * v / period)
                           + harmonic * std::cos(2 * pi * h / period);
        score = std::lround(1000000 * value);
      }
      const unsigned tie = ((x * 73 + y * 151 + x * y * 17)
                            ^ (x * 31 + y * 47)) % 257;
      points.push_back({score, tie, y * size + x});
    }
  }
  std::sort(points.begin(), points.end(), [](const point &a, const point &b) {
    if (a.score != b.score) return a.score < b.score;
    if (a.tie != b.tie) return a.tie < b.tie;
    return a.index < b.index;
  });

  std::vector<uint8_t> small(size * size);
  for (size_t rank = 0; rank < points.size(); ++rank) {
    const double level = (rank + 0.5) / points.size();
    const double curve = text && !checker
        ? std::pow(std::sin(pi / 2 * std::pow(level, 0.8)), 2)
        : std::pow(level, size == 8 ? 1.0 : 0.85);
    small[points[rank].index] = static_cast<uint8_t>(std::min(254, int(curve * 255)));
  }

  lut::tile result;
  for (unsigned y = 0; y < 32; ++y)
    for (unsigned x = 0; x < 32; ++x)
      result[y * 32 + x] = small[(y % size) * size + x % size];
  return result;
}

lut::tile staggered_ramp_screen(unsigned period, unsigned band_height, bool text) {
  lut::tile result;
  for (unsigned y = 0; y < 32; ++y) {
    const double band_position = double(y % band_height) / (band_height - 1);
    for (unsigned x = 0; x < 32; ++x) {
      const unsigned shift = (y / band_height % 2) * (period / 2);
      const double position = ((x + shift) % period + 0.5) / period;
      const double level = text
          ? 0.5 + (position - 0.5 + 0.25 * band_position)
                    * (6.0 - 4.5 * band_position)
          : position + 0.4 * ((y % band_height + 0.5) / band_height - 0.5);
      result[y * 32 + x] = static_cast<uint8_t>(
          std::max(0.0, std::min(254.0, level * 255)));
    }
  }
  return result;
}

}  // namespace

lut::tile lut_0300_g09::generate() const {
  return clustered_screen(8, 4, 2, 1, 1, 0, 1, false, false);
}

lut::tile lut_0300_t09::generate() const {
  return clustered_screen(8, 4, 1, 1, 1, 0, 1, true, true);
}

lut::tile lut_0600_g09::generate() const {
  return clustered_screen(32, 8, 4, 5, 1, 0, 1, false, false);
}

lut::tile lut_0600_t09::generate() const {
  return clustered_screen(32, 4, 3, 2, 0.7, -0.5, -1, true, false);
}

lut::tile lut_hq1200_g09::generate() const {
  tile result = staggered_ramp_screen(16, 8, false);
  for (unsigned y = 0; y < 32; y += 2) {
    for (unsigned x = 0; x < 32; x += 2) {
      const unsigned i = y * 32 + x;
      const uint8_t average = (result[i] + result[i + 1]
                              + result[i + 32] + result[i + 33]) / 4;
      result[i] = result[i + 1] = result[i + 32] = result[i + 33] = average;
    }
  }
  return result;
}

lut::tile lut_hq1200_t09::generate() const {
  return staggered_ramp_screen(8, 4, true);
}

std::unique_ptr<lut> make_generated_lut(const std::string &name) {
  if (name == "0300-G09.bin") return std::unique_ptr<lut>(new lut_0300_g09);
  if (name == "0300-T09.bin") return std::unique_ptr<lut>(new lut_0300_t09);
  if (name == "0600-G09.bin") return std::unique_ptr<lut>(new lut_0600_g09);
  if (name == "0600-T09.bin") return std::unique_ptr<lut>(new lut_0600_t09);
  if (name == "HQ1200-G09.bin") return std::unique_ptr<lut>(new lut_hq1200_g09);
  if (name == "HQ1200-T09.bin") return std::unique_ptr<lut>(new lut_hq1200_t09);
  return nullptr;
}
