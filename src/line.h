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

#ifndef LINE_H
#define LINE_H

#include <stdint.h>
#include <vector>

std::vector<uint8_t> encode_line(
    const std::vector<uint8_t> &line,
    const std::vector<uint8_t> &reference);

std::vector<uint8_t> encode_line(
    const std::vector<uint8_t> &line);

// The same encodings in mode 1032 (the 1200 dpi modes of the
// rastertobrother2290, 2300, 5000 and 5450 filters): the units are 16-bit
// words, so `line` has an even number of bytes, and a line has a two-byte
// header.
std::vector<uint8_t> encode_line_words(
    const std::vector<uint8_t> &line,
    const std::vector<uint8_t> &reference);

std::vector<uint8_t> encode_line_words(
    const std::vector<uint8_t> &line);

#endif  // LINE_H
