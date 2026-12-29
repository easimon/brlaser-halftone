// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright 2013 Peter De Wachter and the brlaser contributors
// Copyright 2026 Markus Dobel
// See COPYRIGHT.md.

#ifndef DITHER_H
#define DITHER_H

#include <stdint.h>
#include <array>
#include <memory>
#include <string>
#include <vector>

class ditherer {
 public:
  // Load a 32x32 threshold tile; errors include the filename.
  static std::unique_ptr<ditherer> load(const std::string &path,
                                        std::string &error);

  // Input is ink density (0 white, 255 black); output is packed MSB-first.
  // The tile starts at the first raster pixel, so padding added around the
  // raster (left_pad columns, top_pad rows) does not shift the pattern.
  // `row_divisor` lines share one tile row; 2 gives the tables that are
  // indexed by 300 dpi rows while the output has 600 dpi rows. top_pad must
  // then be a multiple of it.
  void start_page(unsigned left_pad = 0, unsigned top_pad = 0,
                  unsigned row_divisor = 1);
  void dither_line(const std::vector<uint8_t> &gray,
                   std::vector<uint8_t> &out);
  // Like dither_line, but a pixel is also black where `force` is non-zero,
  // whatever its density and threshold.
  void dither_line(const std::vector<uint8_t> &gray,
                   const std::vector<uint8_t> &force,
                   std::vector<uint8_t> &out);

 private:
  ditherer() : row_(0), column_(0), divisor_(1), lines_in_row_(0) {}
  std::array<uint8_t, 32 * 32> tile_;
  unsigned row_;
  unsigned column_;
  unsigned divisor_;
  unsigned lines_in_row_;
};

#endif  // DITHER_H
