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

#include <algorithm>
#include "lest.hpp"
#include "../src/dither.h"
#include <stdio.h>
#include <unistd.h>

typedef std::vector<uint8_t> vec;

class lut_fixture {
 public:
  explicit lut_fixture(const vec &contents) {
    char name[] = "/tmp/brlaser-screen-test.XXXXXX";
    int fd = mkstemp(name);
    if (fd < 0) throw std::runtime_error("mkstemp failed");
    path = name;
    FILE *f = fdopen(fd, "wb");
    if (!f) {
      close(fd);
      unlink(path.c_str());
      throw std::runtime_error("fdopen failed");
    }
    const bool written = fwrite(contents.data(), 1, contents.size(), f) == contents.size();
    const bool closed = fclose(f) == 0;
    if (!written || !closed) {
      unlink(path.c_str());
      throw std::runtime_error("fixture write failed");
    }
  }
  ~lut_fixture() { unlink(path.c_str()); }
  std::string path;
};

vec valid_lut() {
  const std::string header = "BRML00320032";
  vec data(header.begin(), header.end());
  data.resize(12 + 1024, 128);
  data[12 + 1] = 0;
  data[12 + 32] = 255;
  return data;
}

const lest::test specification[] = {
  "Strict threshold, MSB packing and horizontal repetition",
  [] {
    lut_fixture f(valid_lut());
    std::string error;
    auto d = ditherer::load(f.path, error);
    EXPECT(d != nullptr);
    vec in(34, 128), out;
    in[0] = 129;
    in[2] = 127;
    in[32] = 129;
    d->dither_line(in, out);
    EXPECT((out == vec{0xc0, 0, 0, 0, 0xc0}));
  },
  "Padding does not shift the tile origin",
  [] {
    lut_fixture f(valid_lut());
    std::string error;
    auto d = ditherer::load(f.path, error);
    EXPECT(d != nullptr);
    vec in(34, 128), padded(40, 0), plain, shifted;
    in[0] = 129;
    in[2] = 127;
    in[32] = 129;
    std::copy(in.begin(), in.end(), padded.begin() + 5);
    d->start_page();
    d->dither_line(in, plain);
    d->start_page(5);
    d->dither_line(padded, shifted);
    vec expected(shifted.size());
    for (size_t x = 0; x < in.size(); ++x) {
      if (plain[x / 8] & (0x80 >> (x % 8))) {
        size_t px = x + 5;
        expected[px / 8] |= 0x80 >> (px % 8);
      }
    }
    EXPECT(shifted == expected);
  },
  "Rows repeat and reset between pages",
  [] {
    lut_fixture f(valid_lut());
    std::string error;
    auto d = ditherer::load(f.path, error);
    EXPECT(d != nullptr);
    vec out;
    d->dither_line(vec{255}, out);
    EXPECT((out == vec{0x80}));
    d->dither_line(vec{255}, out);
    EXPECT((out == vec{0x00}));
    for (int i = 2; i < 32; ++i) d->dither_line(vec{255}, out);
    d->dither_line(vec{255}, out);
    EXPECT((out == vec{0x80}));
    d->dither_line(vec{255}, out);
    d->start_page();
    d->dither_line(vec{255}, out);
    EXPECT((out == vec{0x80}));
  },
  "Rows can be shared by several lines and pixels can be forced black",
  [] {
    lut_fixture f(valid_lut());
    std::string error;
    auto d = ditherer::load(f.path, error);
    EXPECT(d != nullptr);
    vec out;
    // Tile row 1 has a threshold of 255 in column 0, so full black stays white
    // there. With two lines per tile row the pattern is 0 0 1 1 0 0 ...
    d->start_page(0, 0, 2);
    std::vector<int> bits;
    for (int i = 0; i < 6; ++i) {
      d->dither_line(vec{255}, out);
      bits.push_back(out[0] >> 7);
    }
    EXPECT((bits == std::vector<int>{1, 1, 0, 0, 1, 1}));
    // Padding lines count: two padding lines are one tile row, so the first
    // raster line uses tile row 0 again.
    d->start_page(0, 2, 2);
    d->dither_line(vec{0}, out);
    d->dither_line(vec{0}, out);
    d->dither_line(vec{255}, out);
    EXPECT((out == vec{0x80}));
    // A forced pixel is black whatever its density.
    d->start_page();
    d->dither_line(vec{0, 0, 0}, vec{0, 1, 0}, out);
    EXPECT((out == vec{0x40}));
  },
  "Missing, malformed, truncated and oversized LUTs are rejected",
  [] {
    vec data = valid_lut();
    std::string error;
    EXPECT(!ditherer::load("/nonexistent-brlaser-screen-test", error));
    EXPECT(error.find("/nonexistent-brlaser-screen-test") != std::string::npos);
    data[0] = 'X';
    lut_fixture bad_header(data);
    EXPECT(!ditherer::load(bad_header.path, error));
    data = valid_lut();
    data.pop_back();
    lut_fixture truncated(data);
    EXPECT(!ditherer::load(truncated.path, error));
    data = valid_lut();
    data.push_back(0);
    lut_fixture oversized(data);
    EXPECT(!ditherer::load(oversized.path, error));
  },
};

int main() {
  return lest::run(specification);
}
