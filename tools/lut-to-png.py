#!/usr/bin/env python3
# This file is part of the brlaser printer driver.
#
# brlaser is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 2 of the License, or
# (at your option) any later version.
#
# brlaser is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with brlaser.  If not, see <http://www.gnu.org/licenses/>.

import argparse
from pathlib import Path
import struct
import zlib


def read_lut(path):
    with path.open("rb") as file:
        header = file.read(12)
        if (len(header) != 12 or header[:4] != b"BRML"
                or not header[4:8].isdigit() or not header[8:12].isdigit()):
            raise ValueError(f"{path}: invalid BRML header")
        width, height = int(header[4:8]), int(header[8:12])
        if width == 0 or height == 0:
            raise ValueError(f"{path}: LUT dimensions must be nonzero")
        size = width * height
        pixels = file.read(size + 1)
        if len(pixels) != size:
            raise ValueError(f"{path}: expected exactly {size} threshold bytes")
    return width, height, pixels


def png_chunk(kind, data):
    return (struct.pack(">I", len(data)) + kind + data
            + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF))


def write_png(path, width, height, pixels):
    compressor = zlib.compressobj()
    compressed = []
    for y in range(height):
        compressed.append(compressor.compress(b"\0" + pixels[y * width:(y + 1) * width]))
    compressed.append(compressor.flush())
    header = struct.pack(">IIBBBBB", width, height, 8, 0, 0, 0, 0)
    with path.open("xb") as file:
        file.write(b"\x89PNG\r\n\x1a\n")
        file.write(png_chunk(b"IHDR", header))
        file.write(png_chunk(b"IDAT", b"".join(compressed)))
        file.write(png_chunk(b"IEND", b""))


def main():
    parser = argparse.ArgumentParser(description="Convert a BRML LUT to a grayscale threshold PNG.")
    parser.add_argument("lut", type=Path, help="input LUT file")
    parser.add_argument("png", type=Path, help="output PNG file (must not already exist)")
    args = parser.parse_args()
    try:
        width, height, pixels = read_lut(args.lut)
        write_png(args.png, width, height, pixels)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{parser.prog}: {error}\n")


if __name__ == "__main__":
    main()
