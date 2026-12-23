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

#include <functional>
#include "lest.hpp"
#include "../src/smooth.h"

typedef std::vector<uint8_t> vec;

namespace {

const int kWidth = 24;

// Black to the right of the edge (black_right) or to its left; the edge column
// of each row comes from `edge`.
vec staircase(int height, const std::function<int(int)> &edge,
              bool black_right) {
  vec d(static_cast<size_t>(kWidth) * height, 0);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < kWidth; ++x) {
      const bool black = black_right ? x >= edge(y) : x < edge(y);
      d[static_cast<size_t>(y) * kWidth + x] = black ? 255 : 0;
    }
  }
  return d;
}

int flag(const vec &flags, int y, int x) {
  return flags[static_cast<size_t>(y) * kWidth + x];
}

int total(const vec &flags) {
  int n = 0;
  for (uint8_t f : flags) n += (f & 1) + ((f >> 1) & 1);
  return n;
}

}  // namespace

const lest::test specification[] = {
  "The number of filled rows follows the measured grid",
  [] {
    EXPECT(smooth_rows_filled(1, 5) == 0);
    EXPECT(smooth_rows_filled(2, 1) == 1);
    EXPECT(smooth_rows_filled(2, 9) == 1);
    EXPECT(smooth_rows_filled(3, 1) == 1);
    EXPECT(smooth_rows_filled(4, 2) == 1);
    EXPECT(smooth_rows_filled(4, 3) == 2);
    EXPECT(smooth_rows_filled(7, 5) == 4);
    EXPECT(smooth_rows_filled(7, 6) == 3);
    EXPECT(smooth_rows_filled(8, 6) == 5);
    EXPECT(smooth_rows_filled(8, 7) == 4);
    EXPECT(smooth_rows_filled(12, 10) == 9);
    EXPECT(smooth_rows_filled(12, 11) == 6);
    EXPECT(smooth_rows_filled(12, 12) == 6);
  },

  "A staircase with black on the right fills the first half of each run",
  [] {
    // The edge moves right by one pixel every 4 rows: runs of 4 rows.
    const int height = 40;
    vec d = staircase(height, [](int y) { return 5 + y / 4; }, true);
    vec f = smooth_edges(d, kWidth, height);
    // Rows 8..11 have the edge at 7. Its white pixel next to the black is 6;
    // the run has less black than the one above, so its first two rows get
    // the right half of pixel 6 (bit 1).
    EXPECT(flag(f, 8, 6) == 2);
    EXPECT(flag(f, 9, 6) == 2);
    EXPECT(flag(f, 10, 6) == 0);
    EXPECT(flag(f, 11, 6) == 0);
    EXPECT(flag(f, 12, 7) == 2);
  },

  "A staircase with black on the left fills the last half of each run",
  [] {
    // The edge moves right every 4 rows, so the black area grows downwards.
    const int height = 40;
    vec d = staircase(height, [](int y) { return 5 + y / 4; }, false);
    vec f = smooth_edges(d, kWidth, height);
    // Rows 8..11 have the edge at 7: the white pixel is 7, and the left half
    // of it is filled in the last two rows, next to the larger black area.
    EXPECT(flag(f, 8, 7) == 0);
    EXPECT(flag(f, 9, 7) == 0);
    EXPECT(flag(f, 10, 7) == 1);
    EXPECT(flag(f, 11, 7) == 1);
  },

  "One-row steps, gray pixels and horizontal edges are not smoothed",
  [] {
    const int height = 30;
    vec diagonal = staircase(height, [](int y) { return 3 + y; }, true);
    EXPECT(total(smooth_edges(diagonal, kWidth, height)) == 0);

    vec stripes(static_cast<size_t>(kWidth) * height, 0);
    for (int y = 0; y < height; ++y)
      for (int x = 0; x < kWidth; ++x)
        stripes[static_cast<size_t>(y) * kWidth + x] = x < 10 ? 200 : (x < 14 ? 0 : 255);
    // Gray next to black or white forms no boundary; the straight white to
    // black edge at column 14 has no step.
    EXPECT(total(smooth_edges(stripes, kWidth, height)) == 0);

    vec horizontal(static_cast<size_t>(kWidth) * height, 0);
    for (int y = 10; y < height; ++y)
      for (int x = 0; x < kWidth; ++x)
        horizontal[static_cast<size_t>(y) * kWidth + x] = 255;
    EXPECT(total(smooth_edges(horizontal, kWidth, height)) == 0);
  },

  "The first row of the page does not count as part of a run",
  [] {
    // Rows 0-1 have the edge at 6, rows 2.. at 5 (more black below). Counting
    // row 0, the top run has 2 rows and would fill row 1; without it the run
    // has one row and nothing is filled.
    const int height = 12;
    vec d = staircase(height, [](int y) { return y < 2 ? 6 : 5; }, true);
    vec f = smooth_edges(d, kWidth, height);
    EXPECT(flag(f, 0, 5) == 0);
    EXPECT(flag(f, 1, 5) == 0);
  },

  "The first row counts for the run being filled if the neighbour is shorter",
  [] {
    // Rows 0-1 have the edge at 6, row 2 at 5, rows 3.. at 4. The top run has
    // 2 rows including row 0 and its neighbour 1 row, so row 1 is filled.
    const int height = 12;
    vec d = staircase(height, [](int y) { return y < 2 ? 6 : y < 3 ? 5 : 4; },
                      true);
    vec f = smooth_edges(d, kWidth, height);
    EXPECT(flag(f, 0, 5) == 0);
    EXPECT(flag(f, 1, 5) == 2);
  },

  "The first row never counts as the neighbouring run",
  [] {
    // Row 0 has the edge at 5, rows 1-3 at 6, rows 4.. at 7. Row 0 would be
    // a one-row neighbour above the run of rows 1-3; as it does not count,
    // nothing is filled next to it.
    const int height = 12;
    vec d = staircase(height, [](int y) { return y < 1 ? 5 : y < 4 ? 6 : 7; },
                      true);
    vec f = smooth_edges(d, kWidth, height);
    EXPECT(flag(f, 1, 5) == 0);
  },

  "A row where the white pixel is closed in does not count at the end of a run",
  [] {
    // O: rows 1-6, edge 5. S: rows 7-12, edge 6 (less black). In the last row
    // of S the pixel on the far side of the white pixel (column 4) is black, so
    // S counts 5 rows and fills 2 of them instead of 3.
    const int height = 13;
    vec d = staircase(height, [](int y) { return y < 7 ? 5 : 6; }, true);
    d[static_cast<size_t>(12) * kWidth + 4] = 255;
    vec f = smooth_edges(d, kWidth, height);
    EXPECT(flag(f, 7, 5) == 2);
    EXPECT(flag(f, 8, 5) == 2);
    EXPECT(flag(f, 9, 5) == 0);

    vec open = staircase(height, [](int y) { return y < 7 ? 5 : 6; }, true);
    vec g = smooth_edges(open, kWidth, height);
    EXPECT(flag(g, 9, 5) == 2);
  },
};

int main() {
  return lest::run(specification);
}
