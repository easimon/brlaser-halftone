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

#ifndef SMOOTH_H
#define SMOOTH_H

#include <stdint.h>
#include <vector>

// Edge smoothing of the 300x600dpi mode of the original Brother filters.
//
// The mode doubles every 300 dpi pixel to 2x2 pixels at 600 dpi and, at the
// steps of vertical edges, additionally fills a half pixel. The rule was
// found by comparing original filter output with synthetic edge pages; see
// analysis/model-expansion/edge-smoothing-300x600.py in the workspace.
//
//   * Only pure white (0) and pure black (255) pixels take part; gray
//     pixels are neither and are never filled. Horizontal edges are not
//     smoothed.
//   * A boundary is a white pixel next to a black one, black to its right or
//     to its left; a run is a maximal vertical stretch of one boundary.
//   * Two runs of the same kind one pixel apart that touch end to end form a
//     step. The run S with less black gets the half of its white pixel next
//     to the black filled, in the n rows of S nearest to the step, where
//     len(O) is the length of the run with more black:
//       n = 0                       if len(S) <= 1
//       n = max(1, len(O) - 1)      if len(O) <= len(S) - 2
//       n = len(S) / 2              otherwise
//   * Rows of S where the white pixel is closed in by black on its other
//     side are not counted at either end of S, and the first row of the page
//     is not counted at all.
//
// `density` holds `height` rows of `width` ink densities (255 = black). The
// result has one byte per input pixel: bit 0 means the left half and bit 1
// the right half of the pixel must be printed black, in both of its two
// 600 dpi rows.
std::vector<uint8_t> smooth_edges(const std::vector<uint8_t> &density,
                                  int width, int height);

// Number of rows of the run `shorter` that are filled next to a step with the
// run `other` (exposed for tests).
int smooth_rows_filled(int shorter, int other);

#endif  // SMOOTH_H
