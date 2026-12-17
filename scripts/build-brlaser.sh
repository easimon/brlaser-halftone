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

# build-pkg.sh owns the temporary workspace and consumes its staged root.
ROOT=$(CDPATH='' cd -- "$(dirname "$0")/.." && pwd -P)
WORK=$1
DRIVER=$2
LUT_DIR=$3
PPD_DIR=/Library/Printers/PPDs/Contents/Resources
STAGE="$WORK/root"

cmake -S "$ROOT" -B "$WORK/build" \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
  -DCUPS_CONFIG=/usr/bin/cups-config -DBRLASER_LUT_DIR="$DRIVER/lut"
cmake --build "$WORK/build" --parallel "$(sysctl -n hw.ncpu)"

mkdir -p "$STAGE$DRIVER/libexec" "$STAGE$DRIVER/share" "$STAGE$PPD_DIR"
install -m 755 "$WORK/build/rastertobrlaser" "$STAGE$DRIVER/libexec/rastertobrlaser"
/usr/bin/ppdc -d "$WORK/ppds" "$WORK/build/brlaser.drv"
set -- "$WORK"/ppds/*.ppd
[ -f "$1" ] || { echo "build-brlaser: ppdc generated no PPDs" >&2; exit 1; }
for ppd in "$@"; do
  name=$(basename "$ppd" .ppd)
  sed -e "s#33 rastertobrlaser#33 $DRIVER/libexec/rastertobrlaser#" \
    -e 's#, using Owl-Maintain/brlaser v#, using brlaser-lut v#' "$ppd" > "$WORK/$name.ppd"
  gzip -n -c "$WORK/$name.ppd" > "$STAGE$PPD_DIR/brlaser-lut-$name.ppd.gz"
done

if [ -n "$LUT_DIR" ]; then
  mkdir -p "$STAGE$DRIVER/lut"
  {
    sed -nE 's/.*\/cupsString0 \(([^)]*)\).*/\1/p' "$WORK"/ppds/*.ppd
    sed -nE 's/.*\/cupsString1 \(([^)]*)\).*/\1/p' "$WORK"/ppds/*.ppd
  } | sort -u > "$WORK/lut-names"
  [ -s "$WORK/lut-names" ] || { echo "build-brlaser: no LUT references found in PPDs" >&2; exit 1; }
  while IFS= read -r name; do
    case "$name" in
      ''|.|..|*/*) echo "build-brlaser: invalid LUT filename: $name" >&2; exit 1 ;;
    esac
    lut="$LUT_DIR/$name"
    [ -f "$lut" ] && [ -r "$lut" ] || {
      echo "build-brlaser: required LUT not readable: $lut" >&2; exit 1;
    }
    [ "$(wc -c < "$lut" | tr -d ' ')" = 1036 ] &&
      [ "$(head -c 12 "$lut")" = BRML00320032 ] || {
      echo "build-brlaser: invalid 32x32 LUT: $lut" >&2; exit 1;
    }
    install -m 644 "$lut" "$STAGE$DRIVER/lut/$name"
  done < "$WORK/lut-names"
else
  echo "Warning: no LUTs included; install them separately before printing." >&2
fi

cp "$ROOT/COPYING" "$STAGE$DRIVER/share/COPYING"
tar -czf "$STAGE$DRIVER/share/brlaser-lut-source.tar.gz" -C "$ROOT" \
  CMakeLists.txt config.h.in brlaser.drv.in COPYING README.md ChangeLog \
  modelfamilies.md installer scripts src test tools
