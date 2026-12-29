#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later AND MIT
# Copyright 2026 Markus Dobel
# Copyright 2026 theshiver (derived from build/test-brlaser.sh of
# apple-silicon-printer-drivers, MIT license)
# See COPYRIGHT.md.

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

set -- "$PPD_DIR"/brlaser-halftone-*.ppd.gz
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
