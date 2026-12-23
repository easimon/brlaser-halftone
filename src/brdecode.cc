// A quick-and-dirty tool to convert print files back to pbm images.
//
// Copyright 2013 Peter De Wachter
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.

#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <algorithm>
#include <exception>
#include <vector>
#include <string>

namespace {

const size_t MAX_LINE_SIZE = 2000;

// Raster mode of the current page, from ESC*b<mode>m. Mode 1030 has 8-bit
// units and a one-byte edit count per line. Mode 1032 (the 1200 dpi modes of
// the rastertobrother2290, 2300, 5000 and 5450 filters) has the same edit
// grammar in 16-bit units, and a two-byte line header: 0xff 0xff is an empty
// line, otherwise a flag byte (always 0x30 in the captures) and the edit
// count.
// Two more formats of the older original filters: mode 0 is plain PCL raster
// (ESC*b0m, then "<n>w" and n data bytes per line, a bare "w" is an empty
// line; the mode9 filter), and HBP (@PJL ENTER LANGUAGE = HBP; the 730
// filter), whose raster blocks are "@G", a 24-bit big-endian length and lines
// in the grammar of mode 1030, the page ending with "@F".
int raster_mode = 1030;
bool hbp = false;
size_t bytes_read = 0;

FILE *in_file;
std::vector<std::vector<uint8_t>> page;
std::vector<uint8_t> line;
size_t line_offset;


class unexpected_eof: public std::exception {
 public:
  virtual const char *what() const noexcept {
    return "Unexpected EOF";
  }
};

class line_overflow: public std::exception {
 public:
  virtual const char *what() const noexcept {
    return "Unreasonable long line, aborting";
  }
};


uint8_t get() {
  int ch = getc(in_file);
  if (ch < 0)
    throw unexpected_eof();
  ++bytes_read;
  return ch;
}

unsigned read_overflow() {
  uint8_t ch;
  unsigned sum = 0;
  do {
    ch = get();
    sum += ch;
  } while (ch == 255);
  return sum;
}

size_t unit() {
  return raster_mode == 1032 ? 2 : 1;
}

void read_repeat(uint8_t cmd) {
  uint16_t offset = (cmd >> 5) & 3;
  if (offset == 3)
    offset += read_overflow();
  uint16_t count = cmd & 31;
  if (count == 31)
    count += read_overflow();
  count += 2;
  uint8_t data[2];
  for (size_t i = 0; i < unit(); ++i)
    data[i] = get();

  size_t end = (line_offset + offset + count) * unit();
  if (end > line.size()) {
    if (end > MAX_LINE_SIZE)
      throw line_overflow();
    line.resize(end);
  }
  line_offset += offset;
  for (size_t i = 0; i < count; ++i)
    std::copy_n(data, unit(), line.begin() + (line_offset + i) * unit());
  line_offset += count;
}

void read_substitute(uint8_t cmd) {
  uint16_t offset = (cmd >> 3) & 15;
  if (offset == 15)
    offset += read_overflow();
  uint16_t count = cmd & 7;
  if (count == 7)
    count += read_overflow();
  count += 1;

  size_t end = (line_offset + offset + count) * unit();
  if (end > line.size()) {
    if (end > MAX_LINE_SIZE)
      throw line_overflow();
    line.resize(end);
  }
  line_offset += offset;
  std::generate_n(line.begin() + line_offset * unit(), count * unit(), get);
  line_offset += count;
}

void read_edit() {
  int8_t cmd = get();
  if (cmd < 0) {
    read_repeat(cmd);
  } else {
    read_substitute(cmd);
  }
}

void read_line() {
  bool empty;
  uint8_t num_edits;
  if (raster_mode == 1032) {
    uint8_t flags = get();
    num_edits = get();
    empty = flags == 255 && num_edits == 255;
  } else {
    num_edits = get();
    empty = num_edits == 255;
  }
  if (empty) {
    line.clear();
  } else {
    line_offset = 0;
    for (int i = 0; i < num_edits; ++i) {
      read_edit();
    }
  }
  page.push_back(line);
}

void read_line_of_mode_1030() {
  const int saved = raster_mode;
  raster_mode = 1030;
  read_line();
  raster_mode = saved;
}

void read_block() {
  unsigned count = get();
  count = count * 256 + get();
  for (unsigned i = 0; i < count; ++i) {
    read_line();
  }
}

void read_hbp_block() {
  size_t length = get();
  length = length * 256 + get();
  length = length * 256 + get();
  const size_t end = bytes_read + length;
  while (bytes_read < end) {
    read_line_of_mode_1030();
  }
}

void read_plain_line(unsigned length) {
  line.resize(length);
  for (unsigned i = 0; i < length; ++i)
    line[i] = get();
  page.push_back(line);
}

bool read_page() {
  bool in_esc = false;
  int ch;
  unsigned param = 0;
  std::string tail;

  page.clear();
  line.clear();
  while ((ch = getc(in_file)) >= 0) {
    ++bytes_read;
    if (tail.size() > 40) tail.erase(0, 20);
    tail += static_cast<char>(ch);
    if (ch == '\n' && tail.size() >= 15
        && tail.compare(tail.size() - 15, 15, "LANGUAGE = HBP\n") == 0) {
      hbp = true;
    }
    if (hbp && ch == '@') {
      int next = getc(in_file);
      ++bytes_read;
      if (next == 'G') {
        read_hbp_block();
      } else if (next == 'F') {
        break;
      }
      continue;
    }
    if (ch == '\f') {
      break;
    } else if (ch == 033) {
      in_esc = true;
      param = 0;
    } else if (in_esc && ch >= '0' && ch <= '9') {
      param = param * 10 + (ch - '0');
    } else if (in_esc && ch == 'm') {
      if (param == 0 || param == 1030 || param == 1032)
        raster_mode = param;
      param = 0;
    } else if (in_esc && ch == 'w' && raster_mode == 0) {
      read_plain_line(param);
      param = 0;
    } else if (in_esc && ch == 'w') {
      read_block();
      param = 0;
    } else if (in_esc && (ch >= 'A' && ch <= 'Z')) {
      in_esc = false;
    }
  }
  return !page.empty();
}

void write_pnm(FILE *f) {
  size_t height = page.size();
  size_t width = 0;
  for (auto &l : page) {
    width = std::max(width, l.size());
  }

  fprintf(f, "P4 %zd %zd\n", width * 8, height);
  std::vector<uint8_t> empty(width);
  for (auto &l : page) {
    fwrite(l.data(), 1, l.size(), f);
    fwrite(empty.data(), 1, width - l.size(), f);
  }
}

}  // namespace

int main(int argc, char *argv[]) {
  const char *in_filename;
  std::string out_prefix;

  if (argc > 2) {
    in_filename = argv[1];
    out_prefix = argv[2];  // "-" writes all pages to stdout
  } else if (argc > 1) {
    in_filename = argv[1];
    out_prefix = argv[1];
  } else {
    in_filename = nullptr;
    out_prefix = "page";
  }

  if (in_filename) {
    in_file = fopen(in_filename, "rb");
    if (!in_file) {
      fprintf(stderr, "Can't open file \"%s\"\n", in_filename);
      return 1;
    }
  } else {
    in_file = stdin;
    if (isatty(0)) {
      fprintf(stderr, "No filename given and no input on stdin\n");
      return 1;
    }
  }

  try {
    int page_num = 1;
    while (read_page()) {
      if (out_prefix == "-") {
        // All pages one after another on stdout, each exactly as the
        // corresponding .pbm file would be.
        write_pnm(stdout);
        fprintf(stderr, "page %d\n", page_num);
        ++page_num;
        continue;
      }
      std::string out_filename = out_prefix
        + "-" + std::to_string(page_num) + ".pbm";
      FILE *out_file = fopen(out_filename.c_str(), "wb");
      if (!out_file) {
        fprintf(stderr, "Can't write file \"%s\"\n", out_filename.c_str());
        return 1;
      }
      write_pnm(out_file);
      fclose(out_file);
      fprintf(stderr, "%s\n", out_filename.c_str());
      ++page_num;
    }
  } catch (std::exception &e) {
    fprintf(stderr, "%s\n", e.what());
    return 1;
  }
  return 0;
}
