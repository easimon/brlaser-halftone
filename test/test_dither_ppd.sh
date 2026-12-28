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
GENERATOR=$7
T=$(mktemp -d "${TMPDIR:-/tmp}/brlaser-screen-ppd.XXXXXX")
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
      "$LUTDIR/custom-graphics.bin" "$LUTDIR/custom-text.bin" \
      "$LUTDIR/generated-graphics.bin" "$LUTDIR/generated-text.bin" \
      "$LUTDIR/0600-Brother2-5240.bin" "$LUTDIR/0600-Brother-1030-x600.bin"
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

# ppdc exits 0 even if an included file is missing, but then prints to stderr.
"$PPDC" -d "$T/ppds" "$DRV" 2> "$T/ppdc.err"
[ ! -s "$T/ppdc.err" ] || { cat "$T/ppdc.err" >&2; exit 1; }
set -- "$T"/ppds/*.ppd
if [ ! -f "$1" ]; then
  echo "No PPDs generated" >&2
  exit 1
fi
for ppd in "$T"/ppds/*.ppd; do
  cupstestppd -q -I filters "$ppd"
  if grep -q 'cupsInteger9 \(8\|9\|1[012]\)/' "$ppd"; then
    # 2140, 2030, 1030, 5240, 5340 (job styles 8-12): the table name parts, the
    # job style and the flags come with the halftone choice.
    grep -q '^\*DefaultBRHalfTonePattern: Brother$' "$ppd"
    grep -q '^\*BRHalfTonePattern Brother/.*cupsBitsPerColor 8/cupsString1 (Brother)/cupsInteger9 [89]/cupsInteger8 [0-9]*>>\|^\*BRHalfTonePattern Brother/.*cupsBitsPerColor 8/cupsString1 (Brother)/cupsInteger9 1[012]/cupsInteger8 [0-9]*>>' "$ppd"
    if grep -q '^\*BRHalfTonePattern Generic/' "$ppd"; then
      grep -q '^\*BRHalfTonePattern Generic/.*cupsBitsPerColor 1/cupsInteger9' "$ppd"
    fi
    grep -q '^\*OpenUI \*Resolution/' "$ppd"
    for dpi in 300:32 600:72; do
      grep "^\*Resolution ${dpi%%:*}dpi/" "$ppd" |
        grep -Eq "cupsString0 \(0${dpi%%:*}\).*cupsString2 \(${dpi#*:},0,0,0\)"
    done
    ! grep -q '^\*OpenUI \*BRImproveOutput' "$ppd" || grep -q '^\*BRImproveOutput BRFixIntensity/.*cupsInteger14 2' "$ppd"
    # the 2140 offers Reduce Paper Curl and Improve Toner Fixing separately
    ! grep -q '^\*OpenUI \*BRFixIntensity' "$ppd" || {
      grep -q '^\*BRLessPaperCurl ON/.*cupsInteger14 1' "$ppd"
      grep -q '^\*BRFixIntensity ON/.*cupsInteger4 1' "$ppd"
    }
    continue
  fi
  if grep -q '^\*OpenUI \*BRHalfTonePattern/' "$ppd"; then
    grep -q '^\*DefaultBRHalfTonePattern: Brother$' "$ppd"
    if grep -q 'BRLUTSource' "$ppd"; then
      echo "Unexpected LUT source option in $ppd" >&2
      exit 1
    fi
    grep -q '^\*BRHalfTonePattern Brother4/.*cupsInteger13 1' "$ppd"
    grep -q '^\*BRImproveOutput BRLessPaperCurl/.*cupsInteger14 1' "$ppd"
    grep -q '^\*BRImproveOutput BRFixIntensity/.*cupsInteger14 2' "$ppd"
    if grep -q 'cupsInteger9 [4567]/' "$ppd"; then
      # 2290, 2300, 5000, 5450 (job styles 4-7): LUT family in all tables of a
      # mode, the 1200 dpi modes 2 (HQ) and 5 (true 1200), no padding on the right.
      ! grep -q '^\*OpenUI \*BRReduceGhost' "$ppd" || grep -q 'cupsInteger9 7/' "$ppd"
      grep '^\*Resolution 300dpi/.*cupsBitsPerColor 8' "$ppd" |
        grep -Eq 'cupsInteger12 0/cupsString0 \(0300-G([0-9][0-9])\.bin\)/cupsString1 \(0300-T\1\.bin\)/cupsString2 \([0-9]+,0,0,0\)'
      grep '^\*Resolution 600dpi/.*cupsBitsPerColor 8' "$ppd" |
        grep -Eq 'cupsInteger12 0/cupsString0 \(0600-G([0-9][0-9])\.bin\)/cupsString1 \(0600-T\1\.bin\)/cupsString2 \([0-9]+,0,0,0\)'
      grep '^\*Resolution 1200x600dpi/.*cupsBitsPerColor 8' "$ppd" |
        grep -Eq 'cupsInteger12 2/cupsString0 \(HQ1200-G([0-9][0-9])\.bin\)/cupsString1 \(HQ1200-T\1\.bin\)/cupsString2 \([0-9]+,0,0,0\)'
      if grep -q '^\*Resolution 1200x1200dpi' "$ppd"; then
        grep '^\*Resolution 1200x1200dpi' "$ppd" |
          grep -Eq 'cupsInteger12 5/cupsString0 \(1200-G([0-9][0-9])\.bin\)/cupsString1 \(1200-T\1\.bin\)/cupsString2 \([0-9]+,0,0,0\)'
      fi
    elif grep -q 'cupsInteger9' "$ppd"; then
      # Family 12: job style in cupsInteger9, no ghost option and no trays, a
      # density option, the 300 dpi, 300x600dpi and a 600 dpi or HQ choice.
      ! grep -q '^\*OpenUI \*BRReduceGhost' "$ppd"
      ! grep -q '^\*OpenUI \*InputSlot' "$ppd"
      grep -q '^\*BRDensityAdjustment Default/.*cupsInteger11 0' "$ppd"
      grep -q '^\*BRDensityAdjustment Minus6/.*cupsInteger11 94' "$ppd"
      grep -q '^\*BRDensityAdjustment Plus6/.*cupsInteger11 106' "$ppd"
      grep '^\*Resolution 300dpi/.*cupsBitsPerColor 8' "$ppd" |
        grep -q 'cupsInteger12 0/cupsString0 (0300-G12.bin)/cupsString1 (0300-T12.bin)/cupsString2 (16,0,0,0)'
      grep '^\*Resolution 300x600dpi/.*cupsBitsPerColor 8' "$ppd" |
        grep -Eq 'cupsInteger12 3/cupsString0 \(0600-G12.bin\)/cupsString1 \(0600-T12.bin\)/cupsString2 \(24,0,0,0\)|cupsInteger12 4/cupsString0 \(0300x0600-G12.bin\)/cupsString1 \(0300x0600-T12.bin\)/cupsString2 \(24,0,0,0\)'
      if grep -q '^\*Resolution 1200x600dpi/' "$ppd"; then
        grep '^\*Resolution 1200x600dpi/' "$ppd" |
          grep -q 'cupsInteger12 2/cupsString0 (HQ1200-G12.bin)/cupsString1 (HQ1200-T12.bin)/cupsString2 (40,0,0,0)'
      fi
      if grep -q '^\*Resolution 600dpi/' "$ppd"; then
        grep '^\*Resolution 600dpi/' "$ppd" |
          grep -q 'cupsInteger12 0/cupsString0 (0600-G12.bin)/cupsString1 (0600-T12.bin)/cupsString2 (24,0,0,0)'
      fi
    else
      grep -q '^\*BRReduceGhost True/.*cupsInteger15 1' "$ppd"
      grep '^\*Resolution 600dpi/.*cupsBitsPerColor 8' "$ppd" |
        grep -Eq 'cupsString0 \(0600-G([0-9][0-9])\.bin\)/cupsString1 \(0600-T\1\.bin\)'
      grep '^\*Resolution 1200x600dpi/.*cupsBitsPerColor 8' "$ppd" |
        grep -Eq 'cupsString0 \(HQ1200-G([0-9][0-9])\.bin\)/cupsString1 \(HQ1200-T\1\.bin\)'
      if grep -q '^\*Resolution 300dpi/' "$ppd"; then
        grep '^\*Resolution 300dpi/.*cupsBitsPerColor 8' "$ppd" |
          grep -Eq 'cupsString0 \(0300-G([0-9][0-9])\.bin\)/cupsString1 \(0300-T\1\.bin\)'
      fi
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
grep -q '^\*Resolution 300dpi/.*cupsString2 (32,0,0,0)' "$T/ppds/br7055w.ppd"
grep -q '^\*Resolution 600dpi/.*cupsString2 (72,0,0,0)' "$T/ppds/br7055w.ppd"
grep -q '^\*Resolution 1200x600dpi/.*cupsString2 (144,0,0,0)' "$T/ppds/br7055w.ppd"
grep -q '^\*ImageableArea A4/A4: "18 12 577 830"' "$T/ppds/br7055w.ppd"
grep -q '^\*APICADriver: True$' "$T/ppds/br7055w.ppd"
grep -q '^\*Resolution 600dpi/.*cupsString0 (0600-G09.bin)/cupsString1 (0600-T09.bin)' "$T/ppds/br7055w.ppd"
grep -q '^\*Resolution 300dpi/.*cupsString0 (0300-G09.bin)/cupsString1 (0300-T09.bin)' "$T/ppds/br7055w.ppd"
grep -q '^\*DefaultInputSlot: Auto$' "$T/ppds/br7055w.ppd"
grep -q '^\*InputSlot Auto/Printer Auto-Select: "<</MediaPosition 0>>setpagedevice"' "$T/ppds/br7055w.ppd"
grep -q '^\*InputSlot Tray1/Tray 1: "<</MediaPosition 1>>setpagedevice"' "$T/ppds/br7055w.ppd"
grep -q '^\*InputSlot Manual/Manual: "<</MediaPosition 7>>setpagedevice"' "$T/ppds/br7055w.ppd"
if [ "$(grep -c '^\*InputSlot ' "$T/ppds/br7055w.ppd")" -ne 3 ]; then
  echo "Unexpected DCP-7055W input slot list" >&2
  exit 1
fi
if grep -q '^\*Resolution 2400x600dpi/' "$T/ppds/br7055w.ppd"; then
  echo "Unexpected full-speed HQ comparison option" >&2
  exit 1
fi
sed 's/^\*DefaultBRHalfTonePattern: Brother/*DefaultBRHalfTonePattern: Brother4/' \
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
! grep -aq 'RAS1200MODE' "$T/1200x600dpi.prn"
grep -aq '@PJL SET RESOLUTION = 1200' "$T/1200x600dpi.prn"
grep -aq '@PJL SET PAPERFEEDSPEED = FULL' "$T/1200x600dpi.prn"
grep -aq '@PJL SET PAPERFEEDSPEED = FULL' "$T/graphics.prn"
grep -aq '@PJL SET ECONOMODE = OFF' "$T/graphics.prn"
# Same command order as the original driver.
order=$(grep -a -o '@PJL SET [A-Z]*' "$T/graphics.prn" |
  grep -x -e '@PJL SET ORIENTATION' -e '@PJL SET PAPER' -e '@PJL SET PAGEPROTECT' |
  tr '\n' ',')
[ "$order" = '@PJL SET ORIENTATION,@PJL SET PAPER,@PJL SET PAGEPROTECT,' ]
grep -aqF "$(printf '\033E\033&l0S\033&l7H\033&l1X')" "$T/graphics.prn"
# The DCP-7055W has no density option: no density lines, as in the original.
! grep -aq '@PJL SET DENSITY' "$T/graphics.prn"
grep -aq '@PJL SET LESSPAPERCURL=OFF' "$T/graphics.prn"
grep -aq '@PJL SET FIXINTENSITYUP=OFF' "$T/graphics.prn"
grep -aq '@PJL SET TRANSFERLEVELUP=OFF' "$T/graphics.prn"
grep -aq '@PJL SET MEDIATYPE = REGULAR' "$T/graphics.prn"
for choice in BRLessPaperCurl BRFixIntensity; do
  options="Resolution=600dpi PageSize=A4 MediaType=ENVTHICK BRReduceGhost=True BRImproveOutput=$choice"
  PPD="$T/ppds/br7055w.ppd" /usr/libexec/cups/filter/cgpdftoraster 1 user test 1 \
    "$options" "$T/gray.pdf" > "$T/$choice.ras" 2> "$T/$choice-raster.log"
  "$FILTER" 1 user test 1 "$options" "$T/$choice.ras" \
    > "$T/$choice.prn" 2> "$T/$choice-filter.log"
  grep -aq '@PJL SET TRANSFERLEVELUP=ON' "$T/$choice.prn"
  grep -aq '@PJL SET MEDIATYPE = ENVTHICK' "$T/$choice.prn"
  if [ "$choice" = BRLessPaperCurl ]; then
    grep -aq '@PJL SET LESSPAPERCURL=ON' "$T/$choice.prn"
    grep -aq '@PJL SET FIXINTENSITYUP=OFF' "$T/$choice.prn"
  else
    grep -aq '@PJL SET LESSPAPERCURL=OFF' "$T/$choice.prn"
    grep -aq '@PJL SET FIXINTENSITYUP=ON' "$T/$choice.prn"
  fi
done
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
FIXTURE_HALFTONE=1 "$FIXTURE" K custom-graphics.bin custom-text.bin > "$T/custom-text.ras"
FIXTURE_HALFTONE=1 "$FIXTURE" K > "$T/K-text.ras"
"$FILTER" 1 user test 1 '' "$T/custom-text.ras" > "$T/custom-text.prn" 2> "$T/custom-text.log"
"$FILTER" 1 user test 1 '' "$T/K-text.ras" > "$T/expected-text.prn" 2> "$T/expected-text.log"
cmp "$T/custom-text.prn" "$T/expected-text.prn"
"$FIXTURE" K custom-graphics.bin custom-text.bin custom-text.bin > "$T/switch.ras"
"$FILTER" 1 user test 1 '' "$T/switch.ras" > "$T/switch.prn" 2> "$T/switch.log"
"$DECODER" "$T/switch.prn" "$T/switch" 2> "$T/switch-decode.log"
printf 'P4 16 2\n\076\200\006\000' > "$T/expected-graphics.pbm"
printf 'P4 16 2\n\006\000\006\000' > "$T/expected-text.pbm"
cmp "$T/expected-graphics.pbm" "$T/switch-1.pbm"
cmp "$T/expected-text.pbm" "$T/switch-2.pbm"

# The older filters (job styles 8-12) compose the table name from cupsString0,
# cupsString1 and cupsString3 and need the table file (no table is generated for
# them): an existing 0600-Brother2-5240.bin is used, a missing table is an error
# that names the extraction script.
cp "$LUTDIR/0600-T09.bin" "$LUTDIR/0600-Brother2-5240.bin"
cp "$LUTDIR/0600-T09.bin" "$LUTDIR/0600-Brother-1030-x600.bin"
FIXTURE_STYLE=11 "$FIXTURE" K 0600 Brother2 > "$T/legacy.ras"
"$FILTER" 1 user test 1 '' "$T/legacy.ras" > "$T/legacy.prn" 2> "$T/legacy.log"
! grep -q 'not found' "$T/legacy.log"
FIXTURE_STYLE=10 FIXTURE_VARIANT=-x600 "$FIXTURE" K 0600 Brother > "$T/legacy-variant.ras"
"$FILTER" 1 user test 1 '' "$T/legacy-variant.ras" > "$T/legacy-variant.prn" 2> "$T/legacy-variant.log"
! grep -q 'not found' "$T/legacy-variant.log"
FIXTURE_STYLE=11 "$FIXTURE" K 0600 Brother9 > "$T/legacy-bad.ras"
if "$FILTER" 1 user test 1 '' "$T/legacy-bad.ras" > "$T/legacy-bad.prn" 2> "$T/legacy-bad.log"; then
  echo "A missing table of an older filter was accepted" >&2
  exit 1
fi
grep -q 'no generated LUT is available for 0600-Brother9-5240.bin. Extract Brother.s tables with scripts/lut-extraction/extract-luts.sh' "$T/legacy-bad.log"

# Flag 4 of cupsInteger[8] rounds the raster width up to 32 pixels (10 -> 32).
FIXTURE_FLAGS=4 "$FIXTURE" K custom-graphics.bin custom-text.bin > "$T/width32.ras"
"$FILTER" 1 user test 1 '' "$T/width32.ras" > "$T/width32.prn" 2> "$T/width32.log"
"$DECODER" "$T/width32.prn" "$T/width32" 2> "$T/width32-decode.log"
head -c 7 "$T/width32-1.pbm" | grep -q '^P4 32 2'
"$FIXTURE" K custom-graphics.bin custom-text.bin > "$T/width10.ras"
"$FILTER" 1 user test 1 '' "$T/width10.ras" > "$T/width10.prn" 2> "$T/width10.log"
"$DECODER" "$T/width10.prn" "$T/width10" 2> "$T/width10-decode.log"
head -c 7 "$T/width10-1.pbm" | grep -q '^P4 16 2'

# A missing LUT file falls back to the generated approximation of the same name.
for resolution in 0300 0600 HQ1200; do
  "$GENERATOR" "$resolution-G09.bin" > "$LUTDIR/generated-graphics.bin"
  "$GENERATOR" "$resolution-T09.bin" > "$LUTDIR/generated-text.bin"
  for kind in G T; do
    if [ -f "$LUTDIR/$resolution-${kind}09.bin" ]; then
      mv "$LUTDIR/$resolution-${kind}09.bin" "$T/held-$resolution-$kind"
    fi
  done
  for mode in 0 1; do
    FIXTURE_HALFTONE=$mode "$FIXTURE" K \
      "$resolution-G09.bin" "$resolution-T09.bin" > "$T/generated.ras"
    "$FILTER" 1 user test 1 '' "$T/generated.ras" > "$T/generated.prn" 2> "$T/generated.log"
    grep -q 'not found; using the generated approximation' "$T/generated.log"
    FIXTURE_HALFTONE=$mode "$FIXTURE" K generated-graphics.bin generated-text.bin > "$T/generated-file.ras"
    "$FILTER" 1 user test 1 '' "$T/generated-file.ras" > "$T/generated-file.prn" 2> "$T/generated-file.log"
    cmp "$T/generated.prn" "$T/generated-file.prn"
  done
  for kind in G T; do
    if [ -f "$T/held-$resolution-$kind" ]; then
      mv "$T/held-$resolution-$kind" "$LUTDIR/$resolution-${kind}09.bin"
    fi
  done
done
# 0300 LUTs are absent from the fixture directory: page 1 is generated, page 2 a file.
"$FIXTURE" K 0300-G09.bin 0600-T09.bin 0300-G09.bin > "$T/generated-only.ras"
"$FIXTURE" K 0300-G09.bin 0600-T09.bin 0600-G09.bin > "$T/generated-switch.ras"
"$FILTER" 1 user test 1 '' "$T/generated-only.ras" > "$T/generated-only.prn" 2> "$T/generated-only.log"
"$FILTER" 1 user test 1 '' "$T/generated-switch.ras" > "$T/generated-switch.prn" 2> "$T/generated-switch.log"
"$DECODER" "$T/generated-only.prn" "$T/generated-only" 2> "$T/generated-only-decode.log"
"$DECODER" "$T/generated-switch.prn" "$T/generated-switch" 2> "$T/generated-switch-decode.log"
cmp "$T/generated-only-1.pbm" "$T/generated-switch-1.pbm"
cmp "$T/expected-graphics.pbm" "$T/generated-switch-2.pbm"
"$FIXTURE" K unknown.bin 0600-T09.bin > "$T/unknown-generated.ras"
if "$FILTER" 1 user test 1 '' "$T/unknown-generated.ras" > /dev/null 2> "$T/unknown-generated.log"; then
  echo "Unknown missing LUT was accepted" >&2
  exit 1
fi
grep -q 'no generated LUT is available for unknown.bin' "$T/unknown-generated.log"

"$FIXTURE" K "" 0600-T09.bin > "$T/missing-name.ras"
if "$FILTER" 1 user test 1 '' "$T/missing-name.ras" > "$T/missing-name.prn" 2> "$T/missing-name.log"; then
  echo "Missing LUT filename was accepted" >&2
  exit 1
fi
grep -q 'Invalid or missing Graphics LUT filename' "$T/missing-name.log"
FIXTURE_HALFTONE=1 "$FIXTURE" K "" 0600-T09.bin > "$T/missing-name-text.ras"
"$FILTER" 1 user test 1 '' "$T/missing-name-text.ras" > "$T/selected-text.prn" 2> "$T/selected-text.log"
cmp "$T/selected-text.prn" "$T/expected-text.prn"
FIXTURE_HALFTONE=1 "$FIXTURE" K 0600-G09.bin "" > "$T/missing-text-name.ras"
if "$FILTER" 1 user test 1 '' "$T/missing-text-name.ras" \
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
FIXTURE_PADDING=8,1,16,2 "$FIXTURE" K > "$T/padded.ras"
"$FILTER" 1 user test 1 '' "$T/padded.ras" > "$T/padded.prn" 2> "$T/padded.log"
"$DECODER" "$T/padded.prn" "$T/padded" 2> "$T/padded-decode.log"
printf 'P4 24 5\n\000\000\000\000\076\200\000\006\000\000\000\000\000\000\000' > "$T/expected-padded.pbm"
cmp "$T/expected-padded.pbm" "$T/padded-1.pbm"
for bad in 8 8,1,2 a,b,c,d 8,1,2,3,4 100000,0,0,0; do
  FIXTURE_PADDING=$bad "$FIXTURE" K > "$T/bad-padding.ras"
  if "$FILTER" 1 user test 1 '' "$T/bad-padding.ras" > /dev/null 2> "$T/bad-padding.log"; then
    echo "Invalid padding $bad was accepted" >&2
    exit 1
  fi
  grep -q 'Invalid padding' "$T/bad-padding.log"
done
FIXTURE_HALFTONE=2 "$FIXTURE" K > "$T/invalid.ras"
if "$FILTER" 1 user test 1 '' "$T/invalid.ras" \
    > "$T/invalid.prn" 2> "$T/invalid.log"; then
  echo "Invalid dithering mode was accepted" >&2
  exit 1
fi
grep -q 'Invalid dithering mode in raster header' "$T/invalid.log"

# Every page size sends the PJL PAPER name of the original filter.
for pair in A4:A4 Letter:LETTER Legal:LEGAL Executive:EXECUTIVE A5:A5 \
    A5Rotated:A5L A6:A6 ISOB5:B5 ISOB6:B6 Env10:COM10 EnvDL:DL EnvC5:C5 \
    EnvMonarch:MONARCH 3x5:P3X5 FanFoldGermanLegal:FOLIO EnvPRC5Rotated:DLL \
    B5:JISB5 Postcard:POSTCARD EnvYou4:ENVYOU4 EnvChou3:ENVCHOU3; do
  size=${pair%%:*}
  paper=${pair#*:}
  PPD="$T/ppds/br7055w.ppd" /usr/libexec/cups/filter/cgpdftoraster 1 user test 1 \
    "Resolution=600dpi PageSize=$size" "$T/gray.pdf" \
    > "$T/size-$size.ras" 2> "$T/size-$size-raster.log"
  "$FILTER" 1 user test 1 '' "$T/size-$size.ras" \
    > "$T/size-$size.prn" 2> "$T/size-$size-filter.log"
  grep -aqx "@PJL SET PAPER = $paper" "$T/size-$size.prn"
done

rm "$LUTDIR/0600-G09.bin"
PPD="$T/ppds/br7055w.ppd" /usr/libexec/cups/filter/cgpdftoraster 1 user test 1 \
  'Resolution=600dpi PageSize=A4' "$T/gray.pdf" \
  > "$T/generated-ppd.ras" 2> "$T/generated-ppd-raster.log"
"$FILTER" 1 user test 1 '' "$T/generated-ppd.ras" \
  > "$T/generated-ppd.prn" 2> "$T/generated-ppd-filter.log"
grep -aq '@PJL EOJ' "$T/generated-ppd.prn"
grep -q 'not found; using the generated approximation' "$T/generated-ppd-filter.log"
printf 'invalid' > "$LUTDIR/0600-T09.bin"
if "$FILTER" 1 user test 1 '' "$T/text.ras" > "$T/malformed.prn" 2> "$T/malformed.log"; then
  echo "Malformed LUT was accepted" >&2
  exit 1
fi
grep -q 'invalid or unreadable 32x32 LUT' "$T/malformed.log"
