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
#include <stdio.h>
#include <unistd.h>

typedef std::vector<uint8_t> vec;

class lut_fixture {
 public:
  explicit lut_fixture(const vec &contents) {
    char name[] = "/tmp/brlaser-lut-test.XXXXXX";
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
  "Missing, malformed, truncated and oversized LUTs are rejected",
  [] {
    vec data = valid_lut();
    std::string error;
    EXPECT(!ditherer::load("/nonexistent-brlaser-lut-test", error));
    EXPECT(error.find("/nonexistent-brlaser-lut-test") != std::string::npos);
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
