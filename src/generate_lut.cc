// This file is part of the brlaser printer driver.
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

#include "lut.h"
#include <stdio.h>

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s <0300|0600|HQ1200>-<G|T>09.bin > output.bin\n", argv[0]);
    return 1;
  }
  std::unique_ptr<lut> generator = make_generated_lut(argv[1]);
  if (!generator) {
    fprintf(stderr, "Unknown generated LUT: %s\n", argv[1]);
    return 1;
  }
  const lut::tile data = generator->generate();
  const char header[] = "BRML00320032";
  if (fwrite(header, 1, sizeof(header) - 1, stdout) != sizeof(header) - 1
      || fwrite(data.data(), 1, data.size(), stdout) != data.size()
      || fflush(stdout) != 0) {
    fprintf(stderr, "Cannot write generated LUT\n");
    return 1;
  }
  return 0;
}
