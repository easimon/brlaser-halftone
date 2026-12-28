#!/bin/bash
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

# Extracts the halftone tables (LUTs) of all supported families out of Brother's
# driver packages and prints one line per family. A failure of one family does
# not stop the others. Plain Bash 3.2 (macOS) and standard tools only: find, dd,
# tr, cmp, cp, head, cut, grep, shasum or sha256sum, and hdiutil and pkgutil
# (macOS) or 7z to open a package.
#
# Two kinds of families:
#   09 11 12 13 15 17     the LUT files of the package's "Brother LUT" folder
#                         are copied (their name ends in -G<family>.bin or
#                         -T<family>.bin);
#   730 1030 2030 2140 5240 5340
#                         the tables are built into the rastertobrother<family>
#                         filter program; they are cut out of it at the places
#                         listed in lut-locations.txt (next to this script) and
#                         written as BRML files.

export LC_ALL=C

FAMILIES="09 11 12 13 15 17 730 1030 2030 2140 5240 5340"
WORK=""
MOUNT=""
LOCATIONS="$(cd "$(dirname "$0")" && pwd)/lut-locations.txt"

usage() {
  cat <<EOF
Usage: $(basename "$0") [-o DIR] [-f] SOURCE...

Extracts the LUTs of all families (LUT files 09, 11, 12, 13, 15 and 17, and the
built-in tables of the filters 730, 1030, 2030, 2140, 5240 and 5340) and prints
one line per family.

Give one SOURCE for each driver package you have (.dmg, .pkg or an unpacked
folder). The families are tried in every source in turn: the package versions
1.0.0 and 1.5.0 together contain all of them, each one alone does not.

  -o DIR  write the files to DIR (default: the lut directory of the installed
          driver, /Library/Printers/brlaser-screen/lut, if this script is the
          installed copy in its share/lut-extraction folder, otherwise ./lut;
          created if needed)
  -f      overwrite files in DIR that differ from the extracted ones
  -h      show this help

Exit status: 0 if every family was extracted, 1 if at least one failed.
EOF
}

cleanup() {
  if [ -n "$MOUNT" ]; then
    hdiutil detach -quiet "$MOUNT" >/dev/null 2>&1
  fi
  if [ -n "$WORK" ]; then
    rm -rf "$WORK"
  fi
}
trap cleanup EXIT

sha256_of() {
  if command -v shasum >/dev/null 2>&1; then
    shasum -a 256 "$1" | cut -d' ' -f1
  else
    sha256sum "$1" | cut -d' ' -f1
  fi
}

# Unpack an installer package into the (not yet existing) directory $2.
expand_pkg() {
  local tries payload
  if command -v pkgutil >/dev/null 2>&1; then
    pkgutil --expand-full "$1" "$2" >/dev/null 2>&1 || { echo "cannot unpack $1" >&2; return 1; }
    return 0
  fi
  command -v 7z >/dev/null 2>&1 || { echo "need pkgutil (macOS) or 7z to unpack $1" >&2; return 1; }
  mkdir -p "$2"
  (cd "$2" && 7z x -y -bso0 -bsp0 "$1" >/dev/null 2>&1) || { echo "cannot unpack $1" >&2; return 1; }
  # the payload is an archive inside an archive: unpack it until files appear
  tries=0
  while [ -z "$(find "$2" -name 'Brother LUT' -o -name 'rastertobrother*.bundle' | head -1)" ]; do
    payload=$(find "$2" -maxdepth 1 -type f -name 'Payload*' | head -1)
    tries=$((tries + 1))
    if [ -z "$payload" ] || [ "$tries" -gt 4 ]; then
      echo "no Brother files found in $1" >&2
      return 1
    fi
    mv "$payload" "$2/archive.$tries"
    (cd "$2" && 7z x -y -bso0 -bsp0 "archive.$tries" >/dev/null 2>&1) || { echo "cannot unpack the payload of $1" >&2; return 1; }
    rm -f "$2/archive.$tries"
  done
  return 0
}

# Sets ROOT to a folder in which the files of source $1 (number $2) can be
# searched. Returns 1 with a message if the source cannot be used.
open_source() {
  local src n pkg status
  src=$1
  n=$2
  if [ ! -e "$src" ]; then
    echo "$src does not exist" >&2
    return 1
  fi
  if [ -d "$src" ]; then
    ROOT=$src
    return 0
  fi
  case "$src" in
    *.dmg | *.DMG)
      if command -v hdiutil >/dev/null 2>&1; then
        MOUNT="$WORK/mnt$n"
        mkdir "$MOUNT"
        # "Y" answers the license question some images ask when they are opened
        if ! echo Y | hdiutil attach -nobrowse -readonly -noverify -mountpoint "$MOUNT" "$src" >/dev/null 2>&1; then
          MOUNT=""
          echo "cannot open $src" >&2
          return 1
        fi
        pkg=$(find "$MOUNT" -maxdepth 3 -name '*.pkg' | head -1)
        if [ -z "$pkg" ]; then
          echo "no .pkg in $src" >&2
          hdiutil detach -quiet "$MOUNT" >/dev/null 2>&1
          MOUNT=""
          return 1
        fi
        expand_pkg "$pkg" "$WORK/pkg$n"
        status=$?
        hdiutil detach -quiet "$MOUNT" >/dev/null 2>&1
        MOUNT=""
        [ "$status" -eq 0 ] || return 1
      else
        if ! command -v 7z >/dev/null 2>&1; then
          echo "need hdiutil (macOS) or 7z to open $src" >&2
          return 1
        fi
        mkdir "$WORK/dmg$n"
        (cd "$WORK/dmg$n" && 7z x -y -bso0 -bsp0 "$src" >/dev/null 2>&1) || { echo "cannot open $src" >&2; return 1; }
        pkg=$(find "$WORK/dmg$n" -name '*.pkg' | head -1)
        if [ -z "$pkg" ]; then
          echo "no .pkg in $src" >&2
          return 1
        fi
        expand_pkg "$pkg" "$WORK/pkg$n" || return 1
      fi
      ROOT="$WORK/pkg$n"
      ;;
    *.pkg | *.PKG)
      expand_pkg "$src" "$WORK/pkg$n" || return 1
      ROOT="$WORK/pkg$n"
      ;;
    *)
      echo "$src is neither a .dmg, a .pkg nor a folder" >&2
      return 1
      ;;
  esac
  return 0
}

# Copy $1 to $OUT/$2 unless it is there already. Counts in FILES.
put_file() {
  local dest
  dest="$OUT/$2"
  if [ -e "$dest" ]; then
    if cmp -s "$1" "$dest"; then
      echo "  $2 (unchanged)"
      FILES=$((FILES + 1))
      return 0
    fi
    if [ "$FORCE" != 1 ]; then
      echo "$dest exists and differs; use -f to overwrite it" >&2
      return 1
    fi
  fi
  cp "$1" "$dest" || return 1
  echo "  $2"
  FILES=$((FILES + 1))
  return 0
}

# The resolutions of the LUT files of family $1, as named in the files.
family_resolutions() {
  case "$1" in
    09 | 13) echo "0300 0600 HQ1200" ;;
    11 | 15 | 17) echo "0300 0600 1200 HQ1200" ;;
    12) echo "0300 0300x0600 0600 HQ1200" ;;
  esac
}

# Copy the LUT files of family $1 found under $2, after checking their header
# ("BRML", width and height as four digits each, then width * height bytes).
try_files() {
  local family root found names file name header w h size first missing res kind
  family=$1
  root=$2
  found="$WORK/found"
  names="$WORK/names"
  find "$root" -type f -name "*-[GT]$family.bin" > "$found"
  : > "$names"
  while IFS= read -r file; do
    name=$(basename "$file")
    header=$(head -c 12 "$file")
    w=${header:4:4}
    h=${header:8:4}
    case "$w$h" in
      *[!0-9]*) echo "$file: not a BRML table" >&2; return 1 ;;
    esac
    if [ "${header:0:4}" != BRML ]; then
      echo "$file: not a BRML table" >&2
      return 1
    fi
    size=$(wc -c < "$file" | tr -d ' ')
    if [ "$size" -ne $((12 + 10#$w * 10#$h)) ]; then
      echo "$file: wrong size for ${w}x${h}" >&2
      return 1
    fi
    if grep -qxF "$name" "$names"; then
      # the same name twice (an unpacked folder of both packages): must be equal
      first=$(grep -m1 "/$name\$" "$found")
      if ! cmp -s "$first" "$file"; then
        echo "$file differs from $first" >&2
        return 1
      fi
      continue
    fi
    echo "$name" >> "$names"
    put_file "$file" "$name" || return 1
  done < "$found"
  missing=""
  for res in $(family_resolutions "$family"); do
    for kind in G T; do
      grep -qxF "$res-$kind$family.bin" "$names" || missing="$missing $res-$kind$family.bin"
    done
  done
  if [ -n "$missing" ]; then
    echo "Not in this package:$missing" >&2
    return 1
  fi
  return 0
}

# Write the 32 x 32 BRML table cut from binary $1: $2 = name of the file, $3 = stride,
# $4 = rows, $5 = SHA-256 of the result, $6 = comma separated offsets. The
# stored rows are repeated to 32 bytes and the rows to 32 rows; 255 becomes 254,
# as in the original LUT files.
build_table() {
  local bin name stride rows want offsets first offset i w k
  bin=$1 name=$2 stride=$3 rows=$4 want=$5 offsets=$6
  first=""
  for offset in $(echo "$offsets" | tr ',' ' '); do
    dd if="$bin" bs=1 skip="$offset" count=$((stride * rows)) 2>/dev/null | tr '\377' '\376' > "$WORK/raw"
    : > "$WORK/block"
    i=0
    while [ "$i" -lt "$rows" ]; do
      dd if="$WORK/raw" bs="$stride" skip="$i" count=1 2>/dev/null > "$WORK/row"
      : > "$WORK/wide"
      w=0
      while [ "$w" -lt 32 ]; do
        cat "$WORK/row" >> "$WORK/wide"
        w=$((w + stride))
      done
      head -c 32 "$WORK/wide" >> "$WORK/block"
      i=$((i + 1))
    done
    printf 'BRML00320032' > "$WORK/table.$offset"
    k=0
    while [ "$k" -lt $((32 / rows)) ]; do
      cat "$WORK/block" >> "$WORK/table.$offset"
      k=$((k + 1))
    done
    if [ -z "$first" ]; then
      first="$WORK/table.$offset"
    elif ! cmp -s "$first" "$WORK/table.$offset"; then
      echo "$name: the architectures of $bin hold different tables" >&2
      return 1
    fi
  done
  if [ "$(sha256_of "$first")" != "$want" ]; then
    echo "$name: the table at offset $offsets of $bin is not the expected one" >&2
    return 1
  fi
  put_file "$first" "$name"
}

# Cut the tables of filter $1 out of its program found under $2, if it is a
# known version.
try_binary() {
  local family root binaries made unknown bin sha wanted name stride rows want offsets
  family=$1
  root=$2
  binaries="$WORK/binaries"
  if [ ! -f "$LOCATIONS" ]; then
    echo "$LOCATIONS is missing" >&2
    return 1
  fi
  find "$root" -type f -name "rastertobrother$family" -path '*.bundle/Contents/MacOS/*' > "$binaries"
  if [ ! -s "$binaries" ]; then
    echo "This package has no rastertobrother$family filter." >&2
    return 1
  fi
  made=0
  unknown=""
  while IFS= read -r bin; do
    sha=$(sha256_of "$bin")
    wanted="$WORK/wanted"
    grep "^$family $sha " "$LOCATIONS" > "$wanted"
    if [ ! -s "$wanted" ]; then
      unknown="$unknown $bin ($sha)"
      continue
    fi
    while read -r _ _ name stride rows want offsets; do
      build_table "$bin" "$name" "$stride" "$rows" "$want" "$offsets" || return 1
      made=$((made + 1))
    done < "$wanted"
  done < "$binaries"
  if [ "$made" -eq 0 ]; then
    echo "The rastertobrother$family in this package is not a version this script knows:$unknown" >&2
    return 1
  fi
  return 0
}

# The installed copy lives in <driver>/share/lut-extraction, the tables go to <driver>/lut.
HERE="$(cd "$(dirname "$0")" && pwd)"
case "$HERE" in
  */share/lut-extraction) if [ -d "$HERE/../../lut" ]; then OUT="$(cd "$HERE/../../lut" && pwd)"; else OUT="./lut"; fi ;;
  *) OUT="./lut" ;;
esac
FORCE=0
while getopts "o:fh" opt; do
  case "$opt" in
    o) OUT=$OPTARG ;;
    f) FORCE=1 ;;
    h) usage; exit 0 ;;
    *) usage >&2; exit 2 ;;
  esac
done
shift $((OPTIND - 1))
if [ $# -lt 1 ]; then
  usage >&2
  exit 2
fi

WORK=$(mktemp -d "${TMPDIR:-/tmp}/lut-extract.XXXXXX") || exit 1
mkdir -p "$OUT" || exit 1

# Open every package once.
ROOTS=()
NAMES=()
n=0
for source in "$@"; do
  n=$((n + 1))
  # absolute, because the unpacking changes directory
  if [ -e "$source" ]; then
    source="$(cd "$(dirname "$source")" && pwd)/$(basename "$source")"
  fi
  if open_source "$source" "$n"; then
    ROOTS[${#ROOTS[@]}]=$ROOT
    NAMES[${#NAMES[@]}]=$(basename "$source")
  fi
done
if [ ${#ROOTS[@]} -eq 0 ]; then
  echo "No usable source." >&2
  exit 1
fi

LOG="$WORK/log"
ok=0
failed=0
failed_list=""
for family in $FAMILIES; do
  case "$family" in
    09 | 11 | 12 | 13 | 15 | 17) try=try_files ;;
    *) try=try_binary ;;
  esac
  done_from=""
  count=0
  : > "$LOG"
  index=0
  while [ "$index" -lt ${#ROOTS[@]} ]; do
    FILES=0
    if "$try" "$family" "${ROOTS[$index]}" >> "$LOG" 2>&1; then
      done_from=${NAMES[$index]}
      count=$FILES
      break
    fi
    echo "--- ${NAMES[$index]}: failed" >> "$LOG"
    index=$((index + 1))
  done
  if [ -n "$done_from" ]; then
    echo "OK      $family  $done_from, $count file(s) in $OUT"
    ok=$((ok + 1))
  else
    echo "FAILED  $family"
    sed 's/^/          /' "$LOG"
    failed=$((failed + 1))
    failed_list="$failed_list $family"
  fi
done

echo
echo "$ok of $((ok + failed)) families extracted into $OUT."
if [ "$failed" -gt 0 ]; then
  echo "Failed:$failed_list"
  exit 1
fi
exit 0
