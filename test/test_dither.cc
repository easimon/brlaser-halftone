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
#include "../src/dither.h"
#include <cmath>

typedef std::vector<uint8_t> vec;


const lest::test specification[] = {
  "Empty line packs to empty output",
  [] {
    vec out;
    ditherer::make("threshold")->dither_line(vec{}, out);
    EXPECT(out.empty());
  },

  "A fully black line sets every pixel",
  [] {
    vec out;
    ditherer::make("threshold")->dither_line(vec(8, 255), out);
    EXPECT(out == vec{0xFF});
  },

  "A fully white line clears every pixel",
  [] {
    vec out;
    ditherer::make("threshold")->dither_line(vec(8, 0), out);
    EXPECT(out == vec{0x00});
  },

  "Threshold is inclusive: gray == 128 is black",
  [] {
    // 8 pixels: first is 128 (== threshold -> black), rest are 0.
    vec in(8, 0);
    in[0] = 128;
    vec out;
    ditherer::make("threshold")->dither_line(in, out);
    EXPECT(out == vec{0x80});
  },

  "Gray just below threshold stays white",
  [] {
    vec in(8, 127);
    vec out;
    ditherer::make("threshold")->dither_line(in, out);
    EXPECT(out == vec{0x00});
  },

  "Pixels map to bits most-significant-bit first",
  [] {
    // Alternating black/white: pixels 0,2,4,6 black, 1,3,5,7 white.
    vec in = {255, 0, 255, 0, 255, 0, 255, 0};
    vec out;
    ditherer::make("threshold")->dither_line(in, out);
    EXPECT(out == vec{0xAA});
  },

  "A single pixel occupies only the top bit of the first byte",
  [] {
    vec out;
    ditherer::make("threshold")->dither_line(vec{255}, out);
    EXPECT(out == vec{0x80});
  },

  "Padding bits of a non-multiple-of-8 line are zero",
  [] {
    // 10 pixels: first two black, rest white. Needs 2 bytes; pixels 0 and 1
    // both land in byte 0 (bits 7 and 6), pixel 8/9 are white.
    vec in(10, 0);
    in[0] = 255;
    in[1] = 255;
    vec out;
    ditherer::make("threshold")->dither_line(in, out);
    EXPECT(out.size() == 2);
    EXPECT(out[0] == 0xC0);
    EXPECT(out[1] == 0x00);
  },

  "make() returns nullptr for an unknown strategy",
  [] {
    EXPECT((ditherer::make("nonsense") == nullptr));
  },

  "start_page() is callable and does not change stateless output",
  [] {
    auto d = ditherer::make("threshold");
    d->start_page(4);
    vec out;
    d->dither_line(vec{255, 0, 255, 0}, out);
    EXPECT(out == vec{0xA0});
  },

  "make(\"threshold\") yields a working ditherer",
  [] {
    auto d = ditherer::make("threshold");
    EXPECT((d != nullptr));
    vec out;
    d->dither_line(vec{255, 255, 0, 0}, out);
    EXPECT(out == vec{0xC0});
  },

  "Blue noise preserves tone, nests dots, and resets per page",
  [] {
    auto d = ditherer::make("blue-noise", 100);
    EXPECT((d != nullptr));
    const int size = 256;
    const int pixels = size * size;
    const int levels[] = {0, 1, 32, 128, 200, 254, 255};
    std::vector<vec> previous(size, vec(size / 8, 0));
    for (int level : levels) {
      d->start_page(size);
      int black = 0;
      for (int y = 0; y < size; ++y) {
        vec out;
        d->dither_line(vec(size, level), out);
        EXPECT(out.size() == size / 8);
        for (int x = 0; x < size / 8; ++x) {
          EXPECT((out[x] & previous[y][x]) == previous[y][x]);
          for (int bit = 0; bit < 8; ++bit) {
            black += (out[x] >> bit) & 1;
          }
        }
        previous[y] = out;
      }
      EXPECT(black == (level * pixels + 254) / 255);
    }

    d->start_page(size + 6);
    vec first;
    d->dither_line(vec(size + 6, 128), first);
    EXPECT(first.size() == size / 8 + 1);
    EXPECT((first[size / 8] & 0x03) == 0);
    EXPECT((first[size / 8] & 0xFC) == (first[0] & 0xFC));
    vec line;
    for (int y = 1; y < size; ++y) {
      d->dither_line(vec(size + 6, 128), line);
    }
    d->dither_line(vec(size + 6, 128), line);
    EXPECT(line == first);
    d->start_page(size + 6);
    d->dither_line(vec(size + 6, 128), line);
    EXPECT(line == first);
  },

  "Blue noise tile does not repeat at 64 or 128 pixels",
  [] {
    auto d = ditherer::make("blue-noise", 100);
    d->start_page(256);
    std::vector<vec> image(256);
    for (int y = 0; y < 256; ++y) {
      d->dither_line(vec(256, 128), image[y]);
    }
    for (int offset : {64, 128}) {
      bool horizontal_differs = false;
      bool vertical_differs = false;
      for (int y = 0; y < 256; ++y) {
        vertical_differs |= image[y] != image[(y + offset) % 256];
        for (int x = 0; x < 32; ++x) {
          horizontal_differs |= image[y][x] != image[y][(x + offset / 8) % 32];
        }
      }
      EXPECT(horizontal_differs);
      EXPECT(vertical_differs);
    }
  },

  "Blue noise suppresses low spatial frequencies",
  [] {
    auto d = ditherer::make("blue-noise", 100);
    const int size = 256;
    const double pi = std::acos(-1.0);
    for (int level : {32, 128, 224}) {
      d->start_page(size);
      std::vector<vec> image(size);
      for (int y = 0; y < size; ++y) {
        d->dither_line(vec(size, level), image[y]);
      }
      double low_frequency_power = 0;
      for (int ky = -2; ky <= 2; ++ky) {
        for (int kx = -2; kx <= 2; ++kx) {
          if (kx == 0 && ky == 0) continue;
          double real = 0;
          double imaginary = 0;
          for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
              if (image[y][x / 8] & (0x80 >> (x % 8))) {
                const double phase = 2 * pi * (kx * x + ky * y) / size;
                real += std::cos(phase);
                imaginary += std::sin(phase);
              }
            }
          }
          low_frequency_power += real * real + imaginary * imaginary;
        }
      }
      const double coverage = level / 255.0;
      const double random_power = 24 * size * size * coverage * (1 - coverage);
      EXPECT(low_frequency_power < random_power * 0.5);
    }
  },

  "Default blue-noise correction lightens midtones but preserves endpoints",
  [] {
    auto corrected = ditherer::make("blue-noise");
    auto neutral = ditherer::make("blue-noise", 100);
    for (int level : {0, 147, 255}) {
      corrected->start_page(256);
      neutral->start_page(256);
      int corrected_black = 0;
      int neutral_black = 0;
      for (int y = 0; y < 256; ++y) {
        vec a, b;
        corrected->dither_line(vec(256, level), a);
        neutral->dither_line(vec(256, level), b);
        for (int x = 0; x < 32; ++x) {
          EXPECT((a[x] & b[x]) == a[x]);
          for (int bit = 0; bit < 8; ++bit) {
            corrected_black += (a[x] >> bit) & 1;
            neutral_black += (b[x] >> bit) & 1;
          }
        }
      }
      if (level == 147) {
        // A 50% PDF gray was measured as density 147; the experimental
        // curve maps it near the measured 30% PDF gray (density 92).
        EXPECT(corrected_black == (95 * 65536 + 254) / 255);
        EXPECT(neutral_black == (147 * 65536 + 254) / 255);
      } else {
        EXPECT(corrected_black == neutral_black);
      }
    }
    EXPECT((ditherer::make("blue-noise", 0) == nullptr));
    EXPECT((ditherer::make("blue-noise", 1001) == nullptr));
  },

  "Blue-noise correction does not change the fixed threshold strategy",
  [] {
    auto d = ditherer::make("threshold", 260);
    vec out;
    d->dither_line(vec{0, 127, 128, 255}, out);
    EXPECT(out == vec{0x30});
  },

  "Experimental profile preserves the midpoint and spreads the tonal range",
  [] {
    auto calibrated = ditherer::make(
        "blue-noise", 180, ditherer::blue_noise_profile::dcp7055w);
    auto gamma2 = ditherer::make("blue-noise", 200);
    EXPECT((calibrated != nullptr));
    const int levels[] = {0, 16, 92, 147, 206, 243, 255};
    const int coverage[] = {0, 59, 75, 85, 105, 153, 255};
    int previous_black = -1;
    for (size_t i = 0; i < sizeof(levels) / sizeof(levels[0]); ++i) {
      const int level = levels[i];
      calibrated->start_page(256);
      gamma2->start_page(256);
      int black = 0;
      int baseline_black = 0;
      for (int y = 0; y < 256; ++y) {
        vec a, b;
        calibrated->dither_line(vec(256, level), a);
        gamma2->dither_line(vec(256, level), b);
        for (int x = 0; x < 32; ++x) {
          if (level == 147) EXPECT(a[x] == b[x]);
          for (int bit = 0; bit < 8; ++bit) {
            black += (a[x] >> bit) & 1;
            baseline_black += (b[x] >> bit) & 1;
          }
        }
      }
      EXPECT(black == (coverage[i] * 65536 + 254) / 255);
      EXPECT(black > previous_black);
      if (level == 0 || level == 255) EXPECT(black == baseline_black);
      if (level == 16 || level == 92) EXPECT(black > baseline_black);
      if (level == 206 || level == 243) EXPECT(black < baseline_black);
      previous_black = black;
    }

    auto other_gamma = ditherer::make(
        "blue-noise", 260, ditherer::blue_noise_profile::dcp7055w);
    calibrated->start_page(256);
    other_gamma->start_page(256);
    vec a, b;
    calibrated->dither_line(vec(256, 92), a);
    other_gamma->dither_line(vec(256, 92), b);
    EXPECT(a == b);

    std::vector<vec> previous(256, vec(32, 0));
    for (int level = 0; level < 256; ++level) {
      calibrated->start_page(256);
      for (int y = 0; y < 256; ++y) {
        calibrated->dither_line(vec(256, level), a);
        for (int x = 0; x < 32; ++x) {
          EXPECT((a[x] & previous[y][x]) == previous[y][x]);
        }
        previous[y] = a;
      }
    }

    auto threshold = ditherer::make(
        "threshold", 260, ditherer::blue_noise_profile::dcp7055w);
    threshold->dither_line(vec{0, 127, 128, 255}, a);
    EXPECT(a == vec{0x30});
  },
};


int main() {
  return lest::run(specification);
}
