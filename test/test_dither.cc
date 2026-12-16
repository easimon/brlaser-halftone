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

  "make(\"threshold\") yields a working ditherer",
  [] {
    auto d = ditherer::make("threshold");
    EXPECT((d != nullptr));
    vec out;
    d->dither_line(vec{255, 255, 0, 0}, out);
    EXPECT(out == vec{0xC0});
  },
};


int main() {
  return lest::run(specification);
}
