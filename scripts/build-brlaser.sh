#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later AND MIT
# Copyright 2026 Markus Dobel
# Copyright 2026 theshiver (derived from build/build-brlaser.sh of
# apple-silicon-printer-drivers, MIT license)
# See COPYRIGHT.md.

set -eu
LC_ALL=C
export LC_ALL

HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$HERE/.."
W=$1
DRIVER=$2
OUT="$W/root$DRIVER"
PPD_DIR="$W/root/Library/Printers/PPDs/Contents/Resources"
BUILD_PPD_DIR="$W/build/ppd"

# Build the checked-out sources; no download or extraction is needed.
cmake -S "$ROOT" -B "$W/build" \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
  -DCUPS_CONFIG=/usr/bin/cups-config \
  -DBRLASER_LUT_DIR="$DRIVER/lut"
cmake --build "$W/build" --parallel "$(sysctl -n hw.ncpu 2>/dev/null || echo 2)"
# ppdc exits 0 even if an include file is missing, but then prints to stderr.
/usr/bin/ppdc -d "$W/all" "$W/build/brlaser.drv" 2>"$W/ppdc.err" || { cat "$W/ppdc.err" >&2; exit 1; }
[ ! -s "$W/ppdc.err" ] || { cat "$W/ppdc.err" >&2; echo "build-brlaser: ppdc reported problems" >&2; exit 1; }

# Empty directory for the original LUTs, which users supply themselves.
mkdir -p "$OUT/libexec" "$OUT/share" "$OUT/lut" "$PPD_DIR" "$BUILD_PPD_DIR"
install -m 755 "$W/build/rastertobrlaser" "$OUT/libexec/"
ppd_fixup() {
  sed -e 's#, using Owl-Maintain/brlaser v#, using brlaser-halftone v#' \
      -e "s#33 rastertobrlaser#33 $DRIVER/libexec/rastertobrlaser#" "$1"
}
for p in "$W"/all/*.ppd; do
  [ -f "$p" ] || { echo "build-brlaser: ppdc generated no PPDs" >&2; exit 1; }
  ID=$(basename "$p" .ppd)
  ppd_fixup "$p" > "$BUILD_PPD_DIR/brlaser-halftone-$ID.ppd"
  gzip -n -c "$BUILD_PPD_DIR/brlaser-halftone-$ID.ppd" > "$PPD_DIR/brlaser-halftone-$ID.ppd.gz"
done

# The extraction script and its data file, to get Brother's LUTs from the driver
# packages (extract-luts.sh writes into ../../lut when run from here).
mkdir -p "$OUT/share/lut-extraction"
install -m 755 "$ROOT/scripts/lut-extraction/extract-luts.sh" "$OUT/share/lut-extraction/"
install -m 644 "$ROOT/scripts/lut-extraction/lut-locations.txt" "$ROOT/scripts/lut-extraction/README.md" \
  "$OUT/share/lut-extraction/"

# Ship the exact corresponding source and license with the binary.
cp "$ROOT/COPYING" "$OUT/share/COPYING"
cp "$ROOT/COPYRIGHT.md" "$OUT/share/COPYRIGHT.md"
cp "$ROOT/SUPPORTED-MODELS.md" "$OUT/share/SUPPORTED-MODELS.md"
tar -czf "$OUT/share/brlaser-halftone-source.tar.gz" -C "$ROOT" \
  CMakeLists.txt config.h.in brlaser.drv.in brlaser-models COPYING COPYRIGHT.md README.md ChangeLog \
  SUPPORTED-MODELS.md supported-models.csv installer scripts src test tools

echo "done -> $OUT (brlaser-halftone)"
