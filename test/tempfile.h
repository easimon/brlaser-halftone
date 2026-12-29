// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright 2014-2022 Peter De Wachter and the brlaser contributors
// See COPYRIGHT.md.

#ifndef TEMPFILE_H
#define TEMPFILE_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <cstdint>
#include <vector>

class tempfile {
 public:
  explicit tempfile()
      : ptr_(0),
        size_(0),
        file_(open_memstream(&ptr_, &size_)) {
  }

  ~tempfile() {
    fclose(file_);
    free(ptr_);
  }

  FILE *file() {
    return file_;
  }

  std::vector<uint8_t> data() {
    if (fflush(file_))
      return std::vector<uint8_t>();
    return std::vector<uint8_t>(ptr_, ptr_ + size_);
  }

 private:
  char *ptr_;
  size_t size_;
  FILE *file_;
};

#endif  // TEMPFILE_H
