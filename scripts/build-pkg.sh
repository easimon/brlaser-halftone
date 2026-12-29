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
OUTPUT=
UNSIGNED=0
WITH_LUTS=0
LUT_SOURCES=
usage() {
  cat <<EOF
Usage: $0 [--output package.pkg] [--unsigned] [--with-luts SOURCE...]

  --output FILE      write the package to FILE (default: dist/brlaser-screen-<version>.pkg)
  --unsigned         do not sign the package
  --with-luts        run scripts/lut-extraction/extract-luts.sh while building and put
                     the extracted LUT files into the package, so that the installed
                     driver works without the extraction step. Every SOURCE
                     argument is a Brother driver package (.dmg, .pkg or an unpacked
                     folder), as for extract-luts.sh; give both packages (1.0.0 and
                     1.5.0). The resulting package contains Brother's tables: use it
                     yourself and do not redistribute it.
EOF
}
while [ "$#" -gt 0 ]; do
  case "$1" in
    --output)
      [ "$#" -ge 2 ] && [ -z "$OUTPUT" ] && [ -n "$2" ] || {
        echo "build-pkg: --output requires one path" >&2; exit 1;
      }
      OUTPUT=$2
      shift 2
      ;;
    --unsigned) UNSIGNED=1; shift ;;
    --with-luts) WITH_LUTS=1; shift ;;
    -h|--help) usage; exit 0 ;;
    -*) usage >&2; exit 1 ;;
    *)
      [ -n "$1" ] || { echo "build-pkg: empty source path" >&2; exit 1; }
      LUT_SOURCES="$LUT_SOURCES
$1"
      shift
      ;;
  esac
done
if [ "$WITH_LUTS" -eq 1 ] && [ -z "$LUT_SOURCES" ]; then
  echo "build-pkg: --with-luts needs the Brother driver packages (SOURCE...) to extract from" >&2
  exit 1
fi
if [ "$WITH_LUTS" -eq 0 ] && [ -n "$LUT_SOURCES" ]; then
  echo "build-pkg: source arguments are only used with --with-luts" >&2
  exit 1
fi
while IFS= read -r source; do
  [ -z "$source" ] || [ -e "$source" ] || {
    echo "build-pkg: $source does not exist" >&2; exit 1;
  }
done <<EOF
$LUT_SOURCES
EOF
[ "$(uname -s)" = Darwin ] || { echo "build-pkg: macOS is required" >&2; exit 1; }

VERSION=$(sed -n 's/^[[:space:]]*set(BRLASER_VERSION[[:space:]]*"\([^"]*\)").*/\1/p' "$ROOT/CMakeLists.txt")
case "$VERSION" in
  ''|*[!a-zA-Z0-9._+-]*) echo "build-pkg: invalid BRLASER_VERSION" >&2; exit 1 ;;
esac
if [ -z "$OUTPUT" ]; then
  OUTPUT="$ROOT/dist/brlaser-screen-$VERSION.pkg"
fi
case "$OUTPUT" in
  *.pkg) ;;
  *) echo "build-pkg: output must end in .pkg" >&2; exit 1 ;;
esac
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

WORK=$(mktemp -d "${TMPDIR:-/tmp}/brlaser-screen-package.XXXXXX")
trap 'rm -rf "$WORK"' EXIT
DRIVER=/Library/Printers/brlaser-screen
STAGE="$WORK/root"
"$SCRIPTS/build-brlaser.sh" "$WORK" "$DRIVER"
"$SCRIPTS/test-brlaser.sh" "$WORK" "$DRIVER"

if [ "$WITH_LUTS" -eq 1 ]; then
  # extract-luts.sh exits 0 only if every one of the 12 families was extracted.
  echo "Extracting Brother's LUTs into the package."
  set --
  while IFS= read -r source; do
    [ -z "$source" ] || set -- "$@" "$source"
  done <<EOF
$LUT_SOURCES
EOF
  "$SCRIPTS/lut-extraction/extract-luts.sh" -o "$STAGE$DRIVER/lut" "$@"
  chmod 644 "$STAGE$DRIVER"/lut/*.bin
  [ "$(ls "$STAGE$DRIVER/lut" | wc -l)" -gt 0 ] || {
    echo "build-pkg: no LUT files were extracted" >&2; exit 1;
  }
  echo "Warning: the package contains Brother's LUT files; do not redistribute it." >&2
fi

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

pkgbuild --root "$STAGE" --install-location / --identifier org.brlaser-screen.driver \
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
if [ -d "$OUTPUT" ] && [ ! -L "$OUTPUT" ]; then
  echo "build-pkg: output is a directory: $OUTPUT" >&2
  exit 1
fi
mkdir -p "$ROOT/build/ppd"
install -m 644 "$WORK"/build/ppd/*.ppd "$ROOT/build/ppd/"
mv -fh "$WORK/final.pkg" "$OUTPUT"
echo "Package: $OUTPUT"
echo "Uncompressed PPDs: $ROOT/build/ppd"
