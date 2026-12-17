#!/bin/sh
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

set -eu
LC_ALL=C
export LC_ALL
DRV=$1
PPDC=$2
FILTER=$3
LUTDIR=$4
FIXTURE=$5
DECODER=$6
T=$(mktemp -d "${TMPDIR:-/tmp}/brlaser-lut-ppd.XXXXXX")
created_luts=0
cleanup() {
  result=$?
  if [ "$result" -ne 0 ]; then
    for log in "$T"/*.log; do
      [ ! -f "$log" ] || cat "$log"
    done
  fi
  if [ "$created_luts" -eq 1 ]; then
    rm -f "$LUTDIR/0600-G09.bin" "$LUTDIR/0600-T09.bin" \
      "$LUTDIR/HQ1200-G09.bin" "$LUTDIR/HQ1200-T09.bin" \
      "$LUTDIR/custom-graphics.bin" "$LUTDIR/custom-text.bin"
    rmdir "$LUTDIR"
  fi
  find "$T" -type f -delete
  [ ! -d "$T/ppds" ] || rmdir "$T/ppds"
  rmdir "$T"
  exit "$result"
}
trap cleanup EXIT
mkdir "$LUTDIR"
created_luts=1
{ printf BRML00320032
  dd if=/dev/zero bs=32 count=1 2>/dev/null | tr '\000' '\100'
  dd if=/dev/zero bs=992 count=1 2>/dev/null | tr '\000' '\300'
} > "$LUTDIR/0600-G09.bin"
{ printf BRML00320032; dd if=/dev/zero bs=1024 count=1 2>/dev/null | tr '\000' '\300'; } > "$LUTDIR/0600-T09.bin"
cp "$LUTDIR/0600-G09.bin" "$LUTDIR/HQ1200-G09.bin"
cp "$LUTDIR/0600-T09.bin" "$LUTDIR/HQ1200-T09.bin"

"$PPDC" -d "$T/ppds" "$DRV"
set -- "$T"/ppds/*.ppd
if [ ! -f "$1" ]; then
  echo "No PPDs generated" >&2
  exit 1
fi
for ppd in "$T"/ppds/*.ppd; do
  cupstestppd -q -I filters "$ppd"
  if grep -q '^\*OpenUI \*brlaserDither/' "$ppd"; then
    grep -q '^\*DefaultbrlaserDither: graphics$' "$ppd"
    grep -q '^\*brlaserDither text/.*cupsInteger13 1' "$ppd"
    grep '^\*Resolution 600dpi/.*cupsBitsPerColor 8' "$ppd" |
      grep -Eq 'cupsString0 \(0600-G([0-9][0-9])\.bin\)/cupsString1 \(0600-T\1\.bin\)'
    grep '^\*Resolution 1200x600dpi/.*cupsBitsPerColor 8' "$ppd" |
      grep -Eq 'cupsString0 \(HQ1200-G([0-9][0-9])\.bin\)/cupsString1 \(HQ1200-T\1\.bin\)'
    if grep -q '^\*Resolution 300dpi/' "$ppd"; then
      grep '^\*Resolution 300dpi/.*cupsBitsPerColor 8' "$ppd" |
        grep -Eq 'cupsString0 \(0300-G([0-9][0-9])\.bin\)/cupsString1 \(0300-T\1\.bin\)'
    fi
  else
    grep -q '^\*Resolution 600dpi/.*cupsBitsPerColor 1' "$ppd"
    grep -q '^\*Resolution 1200x600dpi/.*cupsBitsPerColor 1' "$ppd"
  fi
  if grep -q 'brlaserBlueNoise\|blue-noise\|threshold' "$ppd"; then
    echo "Obsolete dithering option in $ppd" >&2
    exit 1
  fi
done
grep -q '^\*Resolution 600dpi/.*cupsString0 (0600-G09.bin)/cupsString1 (0600-T09.bin)' "$T/ppds/br7055w.ppd"
grep -q '^\*Resolution 300dpi/.*cupsString0 (0300-G09.bin)/cupsString1 (0300-T09.bin)' "$T/ppds/br7055w.ppd"
if grep -q '^\*Resolution 2400x600dpi/' "$T/ppds/br7055w.ppd"; then
  echo "Unexpected full-speed HQ comparison option" >&2
  exit 1
fi
sed 's/^\*DefaultbrlaserDither: graphics/*DefaultbrlaserDither: text/' \
  "$T/ppds/br7055w.ppd" > "$T/text.ppd"
sed 's/cupsBitsPerColor 8/cupsBitsPerColor 1/g' \
  "$T/ppds/br7055w.ppd" > "$T/mono.ppd"
awk 'BEGIN {
  object[1] = "<< /Type /Catalog /Pages 2 0 R >>"
  object[2] = "<< /Type /Pages /Kids [3 0 R] /Count 1 >>"
  object[3] = "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Resources << >> /Contents 4 0 R >>"
  stream = "0.5 g 144 400 144 144 re f\n"
  object[4] = sprintf("<< /Length %d >>\nstream\n%sendstream", length(stream), stream)
  pdf = "%PDF-1.4\n"
  for (i = 1; i <= 4; i++) {
    offset[i] = length(pdf)
    pdf = pdf sprintf("%d 0 obj\n%s\nendobj\n", i, object[i])
  }
  xref = length(pdf)
  pdf = pdf "xref\n0 5\n0000000000 65535 f \n"
  for (i = 1; i <= 4; i++)
    pdf = pdf sprintf("%010d 00000 n \n", offset[i])
  printf "%strailer\n<< /Size 5 /Root 1 0 R >>\nstartxref\n%d\n%%%%EOF\n", pdf, xref
}' > "$T/gray.pdf"

for mode in graphics text mono; do
  case "$mode" in
    graphics) ppd="$T/ppds/br7055w.ppd"; bits=8 ;;
    text) ppd="$T/text.ppd"; bits=8 ;;
    mono) ppd="$T/mono.ppd"; bits=1 ;;
  esac
  PPD="$ppd" /usr/libexec/cups/filter/cgpdftoraster 1 user test 1 \
    'Resolution=600dpi PageSize=A4' "$T/gray.pdf" \
    > "$T/$mode.ras" 2> "$T/$mode-raster.log"
  "$FILTER" 1 user test 1 '' "$T/$mode.ras" \
    > "$T/$mode.prn" 2> "$T/$mode-filter.log"
  grep -q "page header: cupsBitsPerColor = $bits$" "$T/$mode-filter.log"
  grep -aq '@PJL EOJ' "$T/$mode.prn"
done
if cmp -s "$T/graphics.prn" "$T/text.prn"; then
  echo "LUT mode did not change the output" >&2
  exit 1
fi
resolution=1200x600dpi
PPD="$T/ppds/br7055w.ppd" /usr/libexec/cups/filter/cgpdftoraster 1 user test 1 \
  "Resolution=$resolution PageSize=A4" "$T/gray.pdf" \
  > "$T/$resolution.ras" 2> "$T/$resolution-raster.log"
"$FILTER" 1 user test 1 '' "$T/$resolution.ras" \
  > "$T/$resolution.prn" 2> "$T/$resolution-filter.log"
grep -q 'page header: HWResolution = 1200 1200$' "$T/$resolution-filter.log"
grep -q 'page header: cupsBitsPerColor = 8$' "$T/$resolution-filter.log"
grep -aq '@PJL EOJ' "$T/$resolution.prn"
grep -aq '@PJL SET RAS1200MODE = TRUE' "$T/1200x600dpi.prn"
grep -aq '@PJL SET RESOLUTION = 600' "$T/1200x600dpi.prn"
"$FILTER" 1 user test 1 'brlaserDither=graphics' "$T/text.ras" \
  > "$T/override.prn" 2> "$T/override.log"
cmp "$T/graphics.prn" "$T/override.prn"
for space in K W; do
  "$FIXTURE" "$space" > "$T/$space.ras"
  "$FILTER" 1 user test 1 '' "$T/$space.ras" > "$T/$space.prn" 2> "$T/$space.log"
done
cmp "$T/K.prn" "$T/W.prn"
cp "$LUTDIR/0600-G09.bin" "$LUTDIR/custom-graphics.bin"
cp "$LUTDIR/0600-T09.bin" "$LUTDIR/custom-text.bin"
"$FIXTURE" K custom-graphics.bin custom-text.bin > "$T/custom.ras"
"$FILTER" 1 user test 1 '' "$T/custom.ras" > "$T/custom.prn" 2> "$T/custom.log"
cmp "$T/K.prn" "$T/custom.prn"
"$FILTER" 1 user test 1 'brlaserDither=text' "$T/custom.ras" > "$T/custom-text.prn" 2> "$T/custom-text.log"
"$FILTER" 1 user test 1 'brlaserDither=text' "$T/K.ras" > "$T/expected-text.prn" 2> "$T/expected-text.log"
cmp "$T/custom-text.prn" "$T/expected-text.prn"
"$FIXTURE" K custom-graphics.bin custom-text.bin custom-text.bin > "$T/switch.ras"
"$FILTER" 1 user test 1 '' "$T/switch.ras" > "$T/switch.prn" 2> "$T/switch.log"
"$DECODER" "$T/switch.prn" "$T/switch" 2> "$T/switch-decode.log"
printf 'P4 16 2\n\076\200\006\000' > "$T/expected-graphics.pbm"
printf 'P4 16 2\n\006\000\006\000' > "$T/expected-text.pbm"
cmp "$T/expected-graphics.pbm" "$T/switch-1.pbm"
cmp "$T/expected-text.pbm" "$T/switch-2.pbm"

"$FIXTURE" K "" 0600-T09.bin > "$T/missing-name.ras"
if "$FILTER" 1 user test 1 '' "$T/missing-name.ras" > "$T/missing-name.prn" 2> "$T/missing-name.log"; then
  echo "Missing LUT filename was accepted" >&2
  exit 1
fi
grep -q 'Invalid or missing Graphics LUT filename' "$T/missing-name.log"
"$FILTER" 1 user test 1 'brlaserDither=text' "$T/missing-name.ras" > "$T/selected-text.prn" 2> "$T/selected-text.log"
cmp "$T/selected-text.prn" "$T/expected-text.prn"
"$FIXTURE" K 0600-G09.bin "" > "$T/missing-text-name.ras"
if "$FILTER" 1 user test 1 'brlaserDither=text' "$T/missing-text-name.ras" \
    > "$T/missing-text-name.prn" 2> "$T/missing-text-name.log"; then
  echo "Missing Text LUT filename was accepted" >&2
  exit 1
fi
grep -q 'Invalid or missing Text LUT filename' "$T/missing-text-name.log"
for name in ../0600-G09.bin /tmp/0600-G09.bin .. 'dir\0600-G09.bin'; do
  "$FIXTURE" K "$name" 0600-T09.bin > "$T/unsafe-name.ras"
  if "$FILTER" 1 user test 1 '' "$T/unsafe-name.ras" > "$T/unsafe-name.prn" 2> "$T/unsafe-name.log"; then
    echo "Unsafe LUT filename was accepted" >&2
    exit 1
  fi
  grep -q 'Invalid or missing Graphics LUT filename' "$T/unsafe-name.log"
done
"$DECODER" "$T/K.prn" "$T/decoded" 2> "$T/decode.log"
printf 'P4 16 2\n\076\200\006\000' > "$T/expected.pbm"
cmp "$T/expected.pbm" "$T/decoded-1.pbm"
cmp "$T/expected.pbm" "$T/decoded-2.pbm"
if "$FILTER" 1 user test 1 'brlaserDither=invalid' "$T/graphics.ras" \
    > "$T/invalid.prn" 2> "$T/invalid.log"; then
  echo "Invalid dithering mode was accepted" >&2
  exit 1
fi
grep -q 'Invalid dithering mode' "$T/invalid.log"

rm "$LUTDIR/0600-G09.bin"
if "$FILTER" 1 user test 1 '' "$T/graphics.ras" > "$T/missing.prn" 2> "$T/missing.log"; then
  echo "Missing LUT was accepted" >&2
  exit 1
fi
grep -q 'Cannot load LUT: .*0600-G09.bin' "$T/missing.log"
printf 'invalid' > "$LUTDIR/0600-T09.bin"
if "$FILTER" 1 user test 1 '' "$T/text.ras" > "$T/malformed.prn" 2> "$T/malformed.log"; then
  echo "Malformed LUT was accepted" >&2
  exit 1
fi
grep -q 'invalid or unreadable 32x32 LUT' "$T/malformed.log"
