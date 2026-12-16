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
DRV=$1
PPDC=$2
FILTER=$3
T=$(mktemp -d "${TMPDIR:-/tmp}/brlaser-dither-ppd.XXXXXX")
cleanup() {
  result=$?
  if [ "$result" -ne 0 ]; then
    for log in "$T/blue-raster.log" "$T/threshold-raster.log" "$T/neutral-raster.log" "$T/profile-raster.log" \
               "$T/blue-filter.log" "$T/threshold-filter.log" "$T/neutral-filter.log" "$T/profile-filter.log" \
               "$T/override.log" "$T/invalid.log"; do
      if [ -f "$log" ]; then cat "$log"; fi
    done
  fi
  rm -f "$T/test.drv" "$T/br7055w.ppd" "$T/threshold.ppd" "$T/neutral.ppd" "$T/profile.ppd" "$T/gray.pdf" \
    "$T/blue.ras" "$T/threshold.ras" "$T/neutral.ras" "$T/profile.ras" \
    "$T/blue.prn" "$T/threshold.prn" "$T/neutral.prn" "$T/profile.prn" "$T/override.prn" "$T/invalid.prn" \
    "$T/blue-raster.log" "$T/threshold-raster.log" "$T/neutral-raster.log" "$T/profile-raster.log" \
    "$T/blue-filter.log" "$T/threshold-filter.log" "$T/neutral-filter.log" "$T/profile-filter.log" \
    "$T/override.log" "$T/invalid.log"
  rmdir "$T"
  exit "$result"
}
trap cleanup EXIT

# Compile just one actual model, including its 300-dpi resolution.
sed '/^{/,$d' "$DRV" > "$T/test.drv"
awk '
  /^{/ { block = ""; inside = 1 }
  inside { block = block $0 "\n" }
  inside && /^}/ {
    if (block ~ /ModelName "DCP-7055W"/) printf "%s", block
    inside = 0
  }
' "$DRV" >> "$T/test.drv"
"$PPDC" -d "$T" "$T/test.drv"
grep -q '^\*DefaultbrlaserDither: blue-noise$' "$T/br7055w.ppd"
grep -q '^\*brlaserDither threshold/.*cupsInteger13 1' "$T/br7055w.ppd"
grep -q '^\*DefaultbrlaserBlueNoiseGamma: 180$' "$T/br7055w.ppd"
grep -q '^\*DefaultbrlaserBlueNoiseProfile: gamma$' "$T/br7055w.ppd"
grep -q '^\*brlaserBlueNoiseProfile dcp7055w/.*cupsInteger15 1' "$T/br7055w.ppd"
sed 's/^\*DefaultbrlaserDither: blue-noise/*DefaultbrlaserDither: threshold/' \
  "$T/br7055w.ppd" > "$T/threshold.ppd"
sed 's/^\*DefaultbrlaserBlueNoiseGamma: 180/*DefaultbrlaserBlueNoiseGamma: 100/' \
  "$T/br7055w.ppd" > "$T/neutral.ppd"
sed 's/^\*DefaultbrlaserBlueNoiseProfile: gamma/*DefaultbrlaserBlueNoiseProfile: dcp7055w/' \
  "$T/br7055w.ppd" > "$T/profile.ppd"

# A minimal PDF with a mid-gray rectangle, so the two strategies differ.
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

for choice in blue threshold neutral profile; do
  case "$choice" in
    blue) ppd="$T/br7055w.ppd" ;;
    threshold) ppd="$T/threshold.ppd" ;;
    neutral) ppd="$T/neutral.ppd" ;;
    profile) ppd="$T/profile.ppd" ;;
  esac
  PPD="$ppd" /usr/libexec/cups/filter/cgpdftoraster 1 user test 1 \
    'Resolution=300dpi PageSize=A4' "$T/gray.pdf" \
    > "$T/$choice.ras" 2> "$T/$choice-raster.log"
  "$FILTER" 1 user test 1 '' "$T/$choice.ras" \
    > "$T/$choice.prn" 2> "$T/$choice-filter.log"
  grep -q 'page header: cupsBitsPerColor = 8$' "$T/$choice-filter.log"
  grep -q 'page header: cupsBitsPerPixel = 8$' "$T/$choice-filter.log"
  grep -q 'page header: cupsColorSpace = 3$' "$T/$choice-filter.log"
  grep -q 'page header: cupsNumColors = 1$' "$T/$choice-filter.log"
  grep -aq '@PJL EOJ' "$T/$choice.prn"
done
if cmp -s "$T/blue.prn" "$T/threshold.prn"; then
  echo "Printer defaults did not change the dithered output" >&2
  exit 1
fi

"$FILTER" 1 user test 1 'brlaserDither=blue-noise' "$T/threshold.ras" \
  > "$T/override.prn" 2> "$T/override.log"
cmp "$T/blue.prn" "$T/override.prn"

if cmp -s "$T/blue.prn" "$T/neutral.prn"; then
  echo "Printer tone correction default did not change the dithered output" >&2
  exit 1
fi
"$FILTER" 1 user test 1 'brlaserBlueNoiseGamma=100' "$T/blue.ras" \
  > "$T/override.prn" 2> "$T/override.log"
cmp "$T/neutral.prn" "$T/override.prn"

if "$FILTER" 1 user test 1 'brlaserBlueNoiseGamma=invalid' "$T/blue.ras" \
    > "$T/invalid.prn" 2> "$T/invalid.log"; then
  echo "Invalid tone correction was accepted" >&2
  exit 1
fi
grep -q 'Invalid blue-noise tone correction' "$T/invalid.log"

if cmp -s "$T/blue.prn" "$T/profile.prn"; then
  echo "Printer profile default did not change the dithered output" >&2
  exit 1
fi
"$FILTER" 1 user test 1 'brlaserBlueNoiseProfile=dcp7055w brlaserBlueNoiseGamma=260' "$T/blue.ras" \
  > "$T/override.prn" 2> "$T/override.log"
cmp "$T/profile.prn" "$T/override.prn"
"$FILTER" 1 user test 1 'brlaserBlueNoiseProfile=gamma' "$T/profile.ras" \
  > "$T/override.prn" 2> "$T/override.log"
cmp "$T/blue.prn" "$T/override.prn"

if "$FILTER" 1 user test 1 'brlaserBlueNoiseProfile=invalid' "$T/blue.ras" \
    > "$T/invalid.prn" 2> "$T/invalid.log"; then
  echo "Invalid profile was accepted" >&2
  exit 1
fi
grep -q 'Invalid blue-noise profile' "$T/invalid.log"
