// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright 2014-2020 Peter De Wachter and the brlaser contributors
// See COPYRIGHT.md.

#include "lest.hpp"
#include <stdint.h>
#include <vector>
#include "tempfile.h"
#include "../src/block.h"

typedef std::vector<uint8_t> vec;

const lest::test specification[] = {
  "A block is created empty",
  [] {
    block b;
    EXPECT(b.empty());
  },

  "Adding a line makes a block no longer empty",
  [] {
    block b;
    b.add_line(vec{1});
    EXPECT(!b.empty());
  },

  "A block has a size limit of about 16 kilobyte",
  [] {
    block b;
    for (int i = 0; i < 16; ++i) {
      EXPECT(b.line_fits(1000));
      b.add_line(vec(1000));
    }
    EXPECT(!b.line_fits(400));
  },

  "Flushing an empty block does nothing",
  [] {
    block b;
    tempfile f;
    b.flush(f.file());
    EXPECT(f.data().empty());
  },

  "Flush() writes the lines to a file with a proper header",
  [] {
    block b;
    for (uint8_t n = 1; n < 6; ++n) {
      b.add_line(vec{n, n});
    }
    tempfile f;
    b.flush(f.file());
    EXPECT(( f.data() == vec{'1','2','w',0,5,1,1,2,2,3,3,4,4,5,5} ));
  },

  "After flush() a block is empty again",
  [] {
    block b;
    b.add_line(vec{1});
    tempfile f;
    b.flush(f.file());
    EXPECT(b.empty());
  }
};

int main() {
  return lest::run(specification);
}
