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

WORK=$1
DRIVER=$2
PPD_DIR="$WORK/root/Library/Printers/PPDs/Contents/Resources"

ctest --test-dir "$WORK/build" --output-on-failure

EXTRACTION="$WORK/root$DRIVER/share/lut-extraction"
[ -x "$EXTRACTION/extract-luts.sh" ] && [ -f "$EXTRACTION/lut-locations.txt" ] || {
  echo "test-brlaser: the LUT extraction script is not staged under $DRIVER/share/lut-extraction" >&2
  exit 1
}
[ -d "$WORK/root$DRIVER/lut" ] || { echo "test-brlaser: the lut directory is not staged" >&2; exit 1; }

set -- "$PPD_DIR"/brlaser-screen-*.ppd.gz
[ -f "$1" ] || { echo "test-brlaser: no staged PPDs found" >&2; exit 1; }
for ppd in "$@"; do
  gzip -dc "$ppd" > "$WORK/test-staged.ppd"
  grep -Fxq "*cupsFilter: \"application/vnd.cups-raster 33 $DRIVER/libexec/rastertobrlaser\"" \
    "$WORK/test-staged.ppd" || {
    echo "test-brlaser: incorrect filter reference in $ppd" >&2
    exit 1
  }
  cupstestppd -q -I filters "$WORK/test-staged.ppd"
done
