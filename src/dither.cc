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

#include "dither.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

std::unique_ptr<ditherer> ditherer::from_tile(const std::array<uint8_t, 32 * 32> &tile) {
  std::unique_ptr<ditherer> result(new ditherer);
  result->tile_ = tile;
  return result;
}

std::unique_ptr<ditherer> ditherer::load(const std::string &path,
                                         std::string &error) {
  FILE *file = fopen(path.c_str(), "rb");
  if (!file) {
    error = path + ": " + strerror(errno);
    return nullptr;
  }
  std::unique_ptr<ditherer> result(new ditherer);
  char header[12];
  const bool valid_header = fread(header, 1, sizeof(header), file) == sizeof(header)
      && memcmp(header, "BRML00320032", sizeof(header)) == 0;
  const bool valid_tile = valid_header
      && fread(result->tile_.data(), 1, result->tile_.size(), file) == result->tile_.size();
  const bool valid_length = valid_tile && fgetc(file) == EOF && !ferror(file);
  if (fclose(file) != 0 || !valid_length) {
    error = path + ": invalid or unreadable 32x32 LUT";
    return nullptr;
  }
  return result;
}

void ditherer::start_page(unsigned left_pad, unsigned top_pad,
                          unsigned row_divisor) {
  divisor_ = row_divisor ? row_divisor : 1;
  lines_in_row_ = top_pad % divisor_;
  row_ = (32 - (top_pad / divisor_) % 32) % 32;
  column_ = (32 - left_pad % 32) % 32;
}

void ditherer::dither_line(const std::vector<uint8_t> &gray,
                           std::vector<uint8_t> &out) {
  dither_line(gray, std::vector<uint8_t>(), out);
}

void ditherer::dither_line(const std::vector<uint8_t> &gray,
                           const std::vector<uint8_t> &force,
                           std::vector<uint8_t> &out) {
  out.assign((gray.size() + 7) / 8, 0);
  for (size_t x = 0; x < gray.size(); ++x) {
    if (gray[x] > tile_[row_ * 32 + (x + column_) % 32]
        || (x < force.size() && force[x])) {
      out[x / 8] |= static_cast<uint8_t>(0x80 >> (x % 8));
    }
  }
  if (++lines_in_row_ >= divisor_) {
    lines_in_row_ = 0;
    row_ = (row_ + 1) % 32;
  }
}
