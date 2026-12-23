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
#include "../src/lut.h"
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
  "Generated LUTs are usable and distinct",
  [] {
    const char *names[] = {"0300-G09.bin", "0300-T09.bin", "0600-G09.bin",
                           "0600-T09.bin", "HQ1200-G09.bin", "HQ1200-T09.bin"};
    std::vector<lut::tile> generated;
    for (const char *name : names) {
      auto source = make_generated_lut(name);
      EXPECT(source != nullptr);
      const auto tile = source->generate();
      EXPECT(tile == source->generate());
      EXPECT(*std::min_element(tile.begin(), tile.end()) < 64);
      EXPECT(*std::max_element(tile.begin(), tile.end()) > 192);
      EXPECT(*std::max_element(tile.begin(), tile.end()) < 255);
      EXPECT(std::find(generated.begin(), generated.end(), tile) == generated.end());
      generated.push_back(tile);

      const std::string header = "BRML00320032";
      vec contents(header.begin(), header.end());
      contents.insert(contents.end(), tile.begin(), tile.end());
      lut_fixture f(contents);
      std::string error;
      auto d = ditherer::load(f.path, error);
      EXPECT(d != nullptr);
      auto direct = ditherer::from_tile(tile);
      vec out, direct_out;
      d->dither_line(vec(32, 128), out);
      direct->dither_line(vec(32, 128), direct_out);
      EXPECT(out == direct_out);
      for (size_t x = 0; x < 32; ++x)
        EXPECT(bool(out[x / 8] & (0x80 >> (x % 8))) == (tile[x] < 128));
    }
    EXPECT(!make_generated_lut("unknown.bin"));
  },
  "Generated 300 dpi screens repeat every eight pixels",
  [] {
    for (const char *name : {"0300-G09.bin", "0300-T09.bin"}) {
      const auto tile = make_generated_lut(name)->generate();
      for (size_t y = 0; y < 32; ++y)
        for (size_t x = 0; x < 32; ++x)
          EXPECT(tile[y * 32 + x] == tile[(y % 8) * 32 + x % 8]);
    }
  },
  "Generated HQ screens have staggered ramp transitions",
  [] {
    const auto graphics = make_generated_lut("HQ1200-G09.bin")->generate();
    const auto text = make_generated_lut("HQ1200-T09.bin")->generate();
    EXPECT(int(graphics[15]) - graphics[16] > 100);
    EXPECT(int(text[7]) - text[8] > 200);
    EXPECT(graphics[0] < graphics[8]);
    EXPECT(graphics[8 * 32] > graphics[8 * 32 + 8]);
    EXPECT(text[0] < text[4]);
    EXPECT(text[4 * 32] > text[4 * 32 + 4]);
    const auto intermediate = [](uint8_t v) { return v > 16 && v < 239; };
    EXPECT(std::count_if(text.begin() + 3 * 32, text.begin() + 3 * 32 + 4,
                         intermediate)
           > std::count_if(text.begin(), text.begin() + 4, intermediate));
  },
  "Generated HQ graphics uses uniform 2x2 threshold blocks",
  [] {
    const auto tile = make_generated_lut("HQ1200-G09.bin")->generate();
    for (size_t y = 0; y < 32; y += 2) {
      for (size_t x = 0; x < 32; x += 2) {
        const size_t i = y * 32 + x;
        EXPECT(tile[i] == tile[i + 1]);
        EXPECT(tile[i] == tile[i + 32]);
        EXPECT(tile[i] == tile[i + 33]);
      }
    }
  },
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
