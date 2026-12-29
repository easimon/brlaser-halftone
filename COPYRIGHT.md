# Copyright and license

## License

brlaser-halftone is free software: you can redistribute it and modify it
under the terms of the GNU General Public License as published by the Free
Software Foundation, either version 2 of the License, or (at your option) any
later version. The full text is in [COPYING](COPYING). The program is
distributed in the hope that it will be useful, but without any warranty;
without even the implied warranty of merchantability or fitness for a
particular purpose.

## Authors

- **brlaser** is the work of Peter De Wachter and the brlaser contributors
  (2013-2025). brlaser-halftone is a fork of it: the BR encoder, the band
  buffering, the job structure and the test framework setup come from
  brlaser. The contributors are named in the git history of the project.
- **brlaser-halftone** (the grayscale input and dithering, the filters and
  PPDs of the Brother models, the tools and the installer) was written by
  Markus Dobel (2026).
- The brlaser-halftone changes were made with the assistance of GitHub
  Copilot, an AI coding assistant. Copilot is a tool, not a copyright holder;
  the commits made with it carry a `Co-authored-by` line, and Markus Dobel
  directed and reviewed the work.

## Source file headers

Every source file starts with a short header: the SPDX license identifier
`GPL-2.0-or-later` (or `GPL-2.0-or-later AND MIT` for the files named under
"Third-party code" that contain MIT-licensed work), the copyright lines of those
who wrote a substantial part of that file, and a pointer to this file. Peter De
Wachter's notice stays in every file that contains code of brlaser. Files
without a header (for example documentation and data files) are covered by the
same license. The full text of the GNU General Public License, version 2, is in
[COPYING](COPYING); it applies to the project as a whole, and the MIT parts
below are compatible with it.

## Third-party code

- `test/lest.hpp` and `test/test_lest.cc` are part of the lest test framework
  by Martin Moene (Boost Software License 1.0); their own notices apply.
- The macOS build and packaging scripts `scripts/build-brlaser.sh`,
  `scripts/test-brlaser.sh` and `scripts/build-pkg.sh` (and the structure of
  `installer/distribution.xml`) grew out of the build tooling of
  [apple-silicon-printer-drivers](https://github.com/theshiver/apple-silicon-printer-drivers)
  by theshiver, which is under the MIT license. That license requires the
  following notice to stay with copies and substantial portions of that work:

  ```text
  MIT License

  Copyright (c) 2026 theshiver

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.
  ```

## Brother

brlaser-halftone is not affiliated with, endorsed by or supported by Brother
Industries, Ltd. Brother and the names of its products are trademarks of their
owner. The halftone tables (LUT files) that the filter reads are Brother's
property. They are not part of this repository; the scripts in
`scripts/lut-extraction/` extract them on your own computer from Brother's
driver packages. A package built with `build-pkg.sh --with-luts` contains them
and must not be redistributed.
