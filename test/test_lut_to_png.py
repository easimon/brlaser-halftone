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

from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib


SCRIPT = Path(__file__).resolve().parents[1] / "tools/lut-to-png.py"


class LutToPngTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.lut = Path(self.temp.name) / "input.bin"
        self.png = Path(self.temp.name) / "output.png"

    def convert(self):
        return subprocess.run(
            [sys.executable, SCRIPT, self.lut, self.png],
            capture_output=True, text=True,
        )

    def test_non_square_lut_preserves_dimensions_and_thresholds(self):
        pixels = bytes([0, 1, 127, 128, 254, 255])
        self.lut.write_bytes(b"BRML00030002" + pixels)
        result = self.convert()
        self.assertEqual(result.returncode, 0, result.stderr)

        png = self.png.read_bytes()
        self.assertEqual(png[:8], b"\x89PNG\r\n\x1a\n")
        chunks = {}
        offset = 8
        while offset < len(png):
            size = struct.unpack_from(">I", png, offset)[0]
            kind = png[offset + 4:offset + 8]
            data = png[offset + 8:offset + 8 + size]
            crc = struct.unpack_from(">I", png, offset + 8 + size)[0]
            self.assertEqual(crc, zlib.crc32(kind + data) & 0xFFFFFFFF)
            chunks[kind] = data
            offset += size + 12
        self.assertEqual(struct.unpack(">IIBBBBB", chunks[b"IHDR"]), (3, 2, 8, 0, 0, 0, 0))
        self.assertEqual(zlib.decompress(chunks[b"IDAT"]), b"\0" + pixels[:3] + b"\0" + pixels[3:])
        self.assertEqual(chunks[b"IEND"], b"")

    def test_invalid_luts_fail_without_creating_output(self):
        cases = (
            b"BRML0003",
            b"XXXX00030002" + b"\0" * 6,
            b"BRML00x30002" + b"\0" * 6,
            b"BRML00000002",
            b"BRML00030002" + b"\0" * 5,
            b"BRML00030002" + b"\0" * 7,
        )
        for data in cases:
            with self.subTest(data=data):
                self.lut.write_bytes(data)
                result = self.convert()
                self.assertNotEqual(result.returncode, 0)
                self.assertTrue(result.stderr)
                self.assertFalse(self.png.exists())

    def test_existing_output_is_not_overwritten(self):
        self.lut.write_bytes(b"BRML00010001\x80")
        self.png.write_bytes(b"existing file")
        result = self.convert()
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(self.png.read_bytes(), b"existing file")


if __name__ == "__main__":
    unittest.main()
