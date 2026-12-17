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

SCRIPTS=$(CDPATH='' cd -- "$(dirname "$0")" && pwd -P)
ROOT=$(dirname "$SCRIPTS")
LUT_DIR=
OUTPUT=
UNSIGNED=0
usage() {
  echo "Usage: $0 [--lut-dir directory] [--output package.pkg] [--unsigned]"
}
while [ "$#" -gt 0 ]; do
  case "$1" in
    --lut-dir)
      [ "$#" -ge 2 ] && [ -z "$LUT_DIR" ] && [ -n "$2" ] || {
        echo "build-pkg: --lut-dir requires one directory" >&2; exit 1;
      }
      LUT_DIR=$2
      shift 2
      ;;
    --output)
      [ "$#" -ge 2 ] && [ -z "$OUTPUT" ] && [ -n "$2" ] || {
        echo "build-pkg: --output requires one path" >&2; exit 1;
      }
      OUTPUT=$2
      shift 2
      ;;
    --unsigned) UNSIGNED=1; shift ;;
    -h|--help) usage; exit 0 ;;
    *) usage >&2; exit 1 ;;
  esac
done
[ "$(uname -s)" = Darwin ] || { echo "build-pkg: macOS is required" >&2; exit 1; }
if [ -n "$LUT_DIR" ]; then
  [ -d "$LUT_DIR" ] || { echo "build-pkg: LUT directory not found: $LUT_DIR" >&2; exit 1; }
  LUT_DIR=$(CDPATH='' cd -- "$LUT_DIR" && pwd -P)
fi

VERSION=$(sed -n 's/^[[:space:]]*set(BRLASER_VERSION[[:space:]]*"\([^"]*\)").*/\1/p' "$ROOT/CMakeLists.txt")
case "$VERSION" in
  ''|*[!a-zA-Z0-9._+-]*) echo "build-pkg: invalid BRLASER_VERSION" >&2; exit 1 ;;
esac
if [ -z "$OUTPUT" ]; then
  OUTPUT="$ROOT/dist/brlaser-lut-$VERSION.pkg"
fi
case "$OUTPUT" in
  *.pkg) ;;
  *) echo "build-pkg: output must end in .pkg" >&2; exit 1 ;;
esac
[ ! -e "$OUTPUT" ] && [ ! -L "$OUTPUT" ] || {
  echo "build-pkg: output already exists: $OUTPUT" >&2; exit 1;
}
mkdir -p "$(dirname "$OUTPUT")"
OUTPUT_DIR=$(CDPATH='' cd -- "$(dirname "$OUTPUT")" && pwd -P)
OUTPUT="$OUTPUT_DIR/$(basename "$OUTPUT")"

find_signing_identity() {
  identities=$(security find-identity -v -p "$1") || return 1
  printf '%s\n' "$identities" | awk -F '"' -v prefix="Developer ID $2: " '
    index($2, prefix) == 1 { print $2; exit }
  '
}

APP_ID=
INSTALLER_ID=
if [ "$UNSIGNED" -eq 0 ]; then
  APP_ID=${CODESIGN_IDENTITY:-}
  INSTALLER_ID=${INSTALLER_SIGN_IDENTITY:-}
  if [ -z "$APP_ID" ]; then
    APP_ID=$(find_signing_identity codesigning Application)
  fi
  if [ -z "$INSTALLER_ID" ]; then
    INSTALLER_ID=$(find_signing_identity basic Installer)
  fi
fi

WORK=$(mktemp -d "${TMPDIR:-/tmp}/brlaser-lut-package.XXXXXX")
trap 'rm -rf "$WORK"' EXIT
DRIVER=/Library/Printers/brlaser-lut
STAGE="$WORK/root"
"$SCRIPTS/build-brlaser.sh" "$WORK" "$DRIVER" "$LUT_DIR"
"$SCRIPTS/test-brlaser.sh" "$WORK" "$DRIVER"

xattr -cr "$STAGE"
find "$STAGE" -name '._*' -type f -delete
for binary in "$STAGE$DRIVER"/libexec/*; do
  lipo -verify_arch arm64 "$binary"
  if [ -n "$APP_ID" ]; then
    echo "Signing $(basename "$binary") with: $APP_ID"
    codesign --force --sign "$APP_ID" --options runtime --timestamp "$binary"
  else
    echo "Ad-hoc signing $(basename "$binary")."
    codesign --force --sign - "$binary"
  fi
  codesign --verify "$binary"
done

pkgbuild --root "$STAGE" --install-location / --identifier org.brlaser-lut.driver \
  --version "$VERSION" "$WORK/component.pkg"
sed "s/@VER@/$VERSION/g" "$ROOT/installer/distribution.xml" > "$WORK/distribution.xml"
productbuild --distribution "$WORK/distribution.xml" --resources "$ROOT/installer" \
  --package-path "$WORK" "$WORK/product.pkg"
if [ -n "$INSTALLER_ID" ]; then
  echo "Signing package with: $INSTALLER_ID"
  productsign --sign "$INSTALLER_ID" --timestamp "$WORK/product.pkg" "$WORK/final.pkg"
  pkgutil --check-signature "$WORK/final.pkg"
  if xcrun notarytool history --keychain-profile notary > "$WORK/notary-history.log" 2>&1; then
    echo "Submitting the signed package to Apple for notarization."
    xcrun notarytool submit "$WORK/final.pkg" --keychain-profile notary --wait \
      --output-format json > "$WORK/notary-result.json" || {
      cat "$WORK/notary-result.json" >&2
      exit 1
    }
    cat "$WORK/notary-result.json"
    [ "$(plutil -extract status raw -o - "$WORK/notary-result.json")" = Accepted ] || {
      echo "build-pkg: notarization was not accepted; package not published" >&2
      exit 1
    }
    xcrun stapler staple "$WORK/final.pkg"
    spctl -a -vv -t install "$WORK/final.pkg"
  else
    cat "$WORK/notary-history.log" >&2
    echo "Warning: notarytool profile 'notary' unavailable; package signed but not notarized." >&2
  fi
else
  echo "Warning: package is unsigned and not notarized." >&2
  mv "$WORK/product.pkg" "$WORK/final.pkg"
fi
# Avoid replacing a package created by another process during the build.
if ! ln "$WORK/final.pkg" "$OUTPUT" 2>/dev/null; then
  # The output may be on another filesystem.
  (set -C; cat "$WORK/final.pkg" > "$OUTPUT") || {
    echo "build-pkg: cannot create output: $OUTPUT" >&2; exit 1;
  }
fi
echo "Package: $OUTPUT"
