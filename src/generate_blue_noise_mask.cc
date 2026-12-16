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

#include <stdint.h>
#include <stdio.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <random>

namespace {

const int mask_size = 256;
const int mask_pixels = mask_size * mask_size;
const int kernel_radius = 6;

// Generate a tileable void-and-cluster threshold mask. Density is the
// Gaussian-filtered binary pattern, updated locally as pixels change.
class mask_generator {
 public:
  mask_generator() : pattern_(), density_(), kernel_() {
    for (int y = -kernel_radius; y <= kernel_radius; ++y) {
      for (int x = -kernel_radius; x <= kernel_radius; ++x) {
        kernel_[(y + kernel_radius) * kernel_width + x + kernel_radius] =
            std::exp(-(x * x + y * y) / (2.0 * 1.5 * 1.5));
      }
    }
  }

  std::array<uint16_t, mask_pixels> generate() {
    std::array<int, mask_pixels> positions;
    for (int i = 0; i < mask_pixels; ++i) {
      positions[i] = i;
    }
    std::mt19937 random(0);
    for (int i = mask_pixels - 1; i > 0; --i) {
      std::swap(positions[i], positions[random() % (i + 1)]);
    }
    const int initial_count = mask_pixels / 10;
    for (int i = 0; i < initial_count; ++i) {
      set(positions[i], true);
    }

    // Relax the initial pattern until moving its tightest cluster to its
    // largest void can no longer lower the Gaussian energy.
    while (true) {
      const int cluster = find_cluster();
      set(cluster, false);
      const int void_pixel = find_void();
      if (density_[void_pixel] + 1e-12 >= density_[cluster]) {
        set(cluster, true);
        break;
      }
      set(void_pixel, true);
    }

    const std::array<bool, mask_pixels> initial_pattern = pattern_;
    const std::array<double, mask_pixels> initial_density = density_;
    std::array<uint16_t, mask_pixels> ranks;
    for (int rank = initial_count - 1; rank >= 0; --rank) {
      const int cluster = find_cluster();
      ranks[cluster] = rank;
      set(cluster, false);
    }

    pattern_ = initial_pattern;
    density_ = initial_density;
    for (int rank = initial_count; rank < mask_pixels; ++rank) {
      const int void_pixel = find_void();
      ranks[void_pixel] = rank;
      set(void_pixel, true);
    }
    return ranks;
  }

 private:
  static const int kernel_width = 2 * kernel_radius + 1;
  std::array<bool, mask_pixels> pattern_;
  std::array<double, mask_pixels> density_;
  std::array<double, kernel_width * kernel_width> kernel_;

  void set(int pixel, bool value) {
    pattern_[pixel] = value;
    const int px = pixel % mask_size;
    const int py = pixel / mask_size;
    const double sign = value ? 1.0 : -1.0;
    for (int y = -kernel_radius; y <= kernel_radius; ++y) {
      const int row = ((py + y + mask_size) % mask_size) * mask_size;
      for (int x = -kernel_radius; x <= kernel_radius; ++x) {
        const int col = (px + x + mask_size) % mask_size;
        density_[row + col] += sign *
            kernel_[(y + kernel_radius) * kernel_width + x + kernel_radius];
      }
    }
  }

  int find_cluster() const {
    int best = -1;
    for (int i = 0; i < mask_pixels; ++i) {
      if (pattern_[i] && (best < 0 || density_[i] > density_[best])) {
        best = i;
      }
    }
    return best;
  }

  int find_void() const {
    int best = -1;
    for (int i = 0; i < mask_pixels; ++i) {
      if (!pattern_[i] && (best < 0 || density_[i] < density_[best])) {
        best = i;
      }
    }
    return best;
  }
};

}  // namespace

int main() {
  const std::array<uint16_t, mask_pixels> mask = mask_generator().generate();
  puts("// This file is part of the brlaser printer driver.");
  puts("//");
  puts("// brlaser is free software: you can redistribute it and/or modify");
  puts("// it under the terms of the GNU General Public License as published by");
  puts("// the Free Software Foundation, either version 2 of the License, or");
  puts("// (at your option) any later version.");
  puts("//");
  puts("// brlaser is distributed in the hope that it will be useful,");
  puts("// but WITHOUT ANY WARRANTY; without even the implied warranty of");
  puts("// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the");
  puts("// GNU General Public License for more details.");
  puts("//");
  puts("// You should have received a copy of the GNU General Public License");
  puts("// along with brlaser.  If not, see <http://www.gnu.org/licenses/>.");
  puts("");
  puts("// Generated by generate_blue_noise_mask; do not edit.");
  puts("#ifndef BLUE_NOISE_MASK_H");
  puts("#define BLUE_NOISE_MASK_H");
  puts("#include <stdint.h>");
  printf("const int blue_noise_mask_size = %d;\n", mask_size);
  printf("const uint16_t blue_noise_mask[%d] = {\n", mask_pixels);
  for (int i = 0; i < mask_pixels; ++i) {
    if (i % 16 == 0) printf("  ");
    printf("%u,", static_cast<unsigned>(mask[i]));
    if (i % 16 == 15) putchar('\n');
    else putchar(' ');
  }
  puts("};");
  puts("#endif  // BLUE_NOISE_MASK_H");
  if (fflush(stdout) != 0 || ferror(stdout)) {
    perror("Writing blue-noise mask");
    return 1;
  }
  return 0;
}
