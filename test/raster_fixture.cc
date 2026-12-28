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

#include <cups/raster.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv) {
  if ((argc != 2 && argc != 4 && argc != 5) ||
      (strcmp(argv[1], "K") && strcmp(argv[1], "W"))) return 1;
  const bool invert = !strcmp(argv[1], "W");
  cups_raster_t *ras = cupsRasterOpen(STDOUT_FILENO, CUPS_RASTER_WRITE);
  if (!ras) return 1;
  cups_page_header2_t h = {};
  h.HWResolution[0] = h.HWResolution[1] = 600;
  h.cupsWidth = 10;
  h.cupsHeight = 2;
  h.cupsBitsPerColor = h.cupsBitsPerPixel = 8;
  h.cupsBytesPerLine = 12;
  h.cupsNumColors = 1;
  h.cupsColorSpace = invert ? CUPS_CSPACE_W : CUPS_CSPACE_K;
  h.cupsInteger[11] = 100;
  if (const char *style = getenv("FIXTURE_STYLE")) h.cupsInteger[9] = atoi(style);
  if (const char *flags = getenv("FIXTURE_FLAGS")) h.cupsInteger[8] = atoi(flags);
  if (const char *halftone = getenv("FIXTURE_HALFTONE")) h.cupsInteger[13] = atoi(halftone);
  const char *graphics = argc >= 4 ? argv[2] : "0600-G09.bin";
  const char *text = argc >= 4 ? argv[3] : "0600-T09.bin";
  if (strlen(graphics) >= sizeof(h.cupsString[0]) ||
      strlen(text) >= sizeof(h.cupsString[1]) ||
      (argc == 5 && strlen(argv[4]) >= sizeof(h.cupsString[0]))) return 1;
  if (const char *padding = getenv("FIXTURE_PADDING")) strncpy(h.cupsString[2], padding, sizeof(h.cupsString[2]) - 1);
  if (const char *variant = getenv("FIXTURE_VARIANT")) strncpy(h.cupsString[3], variant, sizeof(h.cupsString[3]) - 1);
  strcpy(h.cupsString[0], graphics);
  strcpy(h.cupsString[1], text);
  h.NumCopies = 1;
  strcpy(h.MediaType, "PLAIN");
  strcpy(h.cupsPageSizeName, "A4");
  unsigned char pixels[] = {0, 64, 65, 191, 192, 193, 255, 1, 65, 0, 255, 0};
  if (invert) {
    for (unsigned i = 0; i < 10; ++i) pixels[i] = 255 - pixels[i];
  }
  for (int page = 0; page < 2; ++page) {
    if (page == 1 && argc == 5) strcpy(h.cupsString[0], argv[4]);
    if (!cupsRasterWriteHeader2(ras, &h)) return 1;
    for (int line = 0; line < 2; ++line) {
      if (cupsRasterWritePixels(ras, pixels, sizeof(pixels)) != sizeof(pixels)) return 1;
    }
  }
  cupsRasterClose(ras);
  return 0;
}
