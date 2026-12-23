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

#include "smooth.h"
#include <algorithm>

namespace {

struct run {
  int start;  // first row
  int end;    // one past the last row
};

}  // namespace

int smooth_rows_filled(int shorter, int other) {
  if (shorter <= 1) return 0;
  if (other <= shorter - 2) return std::max(1, other - 1);
  return shorter / 2;
}

std::vector<uint8_t> smooth_edges(const std::vector<uint8_t> &density,
                                  int width, int height) {
  std::vector<uint8_t> flags(static_cast<size_t>(width) * height, 0);
  if (width < 3 || height < 2) return flags;
  auto px = [&](int y, int x) {
    return density[static_cast<size_t>(y) * width + x];
  };

  // side 0: black to the right of the boundary at column x (white pixel x-1);
  // side 1: black to the left of it (white pixel x). The neighbouring boundary
  // with more black is at x + step.
  for (int side = 0; side < 2; ++side) {
    const int step = side == 0 ? -1 : +1;
    std::vector<std::vector<run>> runs(width);
    for (int x = 1; x < width; ++x) {
      int start = -1;
      for (int y = 0; y <= height; ++y) {
        bool boundary = false;
        if (y < height) {
          const uint8_t left = px(y, x - 1), right = px(y, x);
          boundary = side == 0 ? (left == 0 && right == 255)
                               : (left == 255 && right == 0);
        }
        if (boundary && start < 0) {
          start = y;
        } else if (!boundary && start >= 0) {
          runs[x].push_back({start, y});
          start = -1;
        }
      }
    }

    for (int x = 1; x < width; ++x) {
      if (runs[x].empty()) continue;
      // The pixel on the other side of the white pixel.
      const int far_x = side == 0 ? x - 2 : x + 1;
      auto closed = [&](int y, bool first_row) {
        return (first_row && y == 0) ||
               (far_x >= 0 && far_x < width && px(y, far_x) == 255);
      };
      // The first page row never counts as the neighbouring run. It counts
      // towards the run being filled only if the neighbour is shorter than
      // the run including that row.
      auto trim = [&](run r, bool first_row) {
        while (r.start < r.end && closed(r.start, first_row)) ++r.start;
        while (r.end > r.start && closed(r.end - 1, first_row)) --r.end;
        return r;
      };
      const int other_x = x + step;
      static const std::vector<run> none;
      const std::vector<run> &others =
          other_x >= 1 && other_x < width ? runs[other_x] : none;
      const int white_x = side == 0 ? x - 1 : x;
      const uint8_t bit = side == 0 ? 2 : 1;

      for (const run &original : runs[x]) {
        const run trimmed = trim(original, true);
        const run full = trim(original, false);
        // A neighbour ending where this run starts lies above it, one
        // starting where it ends lies below it.
        auto fill = [&](const run &neighbour, bool from_start) {
          const run o = trim(neighbour, true);
          const int other_length = o.end - o.start;
          if (other_length == 0) return;
          const run s = other_length < full.end - full.start ? full : trimmed;
          const int n = smooth_rows_filled(s.end - s.start, other_length);
          if (from_start) {
            for (int y = s.start; y < std::min(s.start + n, s.end); ++y) {
              flags[static_cast<size_t>(y) * width + white_x] |= bit;
            }
          } else {
            for (int y = std::max(s.end - n, s.start); y < s.end; ++y) {
              flags[static_cast<size_t>(y) * width + white_x] |= bit;
            }
          }
        };
        auto above = std::lower_bound(
            others.begin(), others.end(), original.start,
            [](const run &r, int row) { return r.end < row; });
        if (above != others.end() && above->end == original.start) {
          fill(*above, true);
        }
        auto below = std::lower_bound(
            others.begin(), others.end(), original.end,
            [](const run &r, int row) { return r.start < row; });
        if (below != others.end() && below->start == original.end) {
          fill(*below, false);
        }
      }
    }
  }
  return flags;
}
