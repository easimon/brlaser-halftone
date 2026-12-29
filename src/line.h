// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright 2013 Peter De Wachter and the brlaser contributors
// Copyright 2026 Markus Dobel
// See COPYRIGHT.md.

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
