#!/bin/sh
# brdecode reads both raster modes of the original filters: mode 1030 (8-bit
# units) and mode 1032 (16-bit units and a two-byte line header).
# usage: test_brdecode.sh BRDECODE
set -eu
BRDECODE=$1
T=$(mktemp -d "${TMPDIR:-/tmp}/brdecode-test.XXXXXX")
trap 'rm -rf "$T"' EXIT

dump() {
  head -n 1 "$1" | tr -d '\n'
  printf '\n'
  tail -c +$(($(head -n 1 "$1" | wc -c) + 1)) "$1" | od -An -tx1 | tr -s ' \n' ' ' | sed 's/^ //;s/ $//'
}

# 1030: line 1 = one edit (substitute, 1 byte) 0xaa, line 2 empty (0xff)
printf '\033*b1030m6w\000\002\001\000\252\377\f' > "$T/m1030.prn"
"$BRDECODE" "$T/m1030.prn" "$T/a" 2> /dev/null
[ "$(dump "$T/a-1.pbm")" = "P4 8 2
aa 00" ]

# 1032: line 1 = flags 0x30, one edit (substitute, 1 word) 0x1234;
#       line 2 = ff ff (empty);
#       line 3 = flags 0x30, one edit (repeat, 3 words) 0xabcd
printf '\033*b1032m14w\000\003\060\001\000\022\064\377\377\060\001\201\253\315\f' > "$T/m1032.prn"
"$BRDECODE" "$T/m1032.prn" "$T/b" 2> /dev/null
[ "$(dump "$T/b-1.pbm")" = "P4 48 3
12 34 00 00 00 00 00 00 00 00 00 00 ab cd ab cd ab cd" ]

# the mode is announced per page: a 1030 page after a 1032 page decodes as 1030
printf '\033*b1032m14w\000\003\060\001\000\022\064\377\377\060\001\201\253\315\f\033*b1030m6w\000\002\001\000\252\377\f' > "$T/both.prn"
"$BRDECODE" "$T/both.prn" "$T/c" 2> /dev/null
[ "$(dump "$T/c-2.pbm")" = "P4 8 2
aa 00" ]

# "-" as output prefix writes all pages to stdout, byte for byte what the .pbm
# files contain, one after another
"$BRDECODE" "$T/both.prn" - 2> /dev/null > "$T/stream.pbm"
cat "$T/c-1.pbm" "$T/c-2.pbm" > "$T/files.pbm"
cmp "$T/stream.pbm" "$T/files.pbm"
[ "$(wc -c < "$T/stream.pbm")" -gt 0 ]

# a truncated job (two lines announced, one present) fails, also in stdout mode
printf '\033*b1030m3w\000\002\377' > "$T/broken.prn"
if "$BRDECODE" "$T/broken.prn" - > /dev/null 2>&1; then
  echo "broken job was accepted" >&2
  exit 1
fi

# mode 0 (plain PCL raster, the mode9 filter): a bare "w" is an empty line,
# "<n>w" is a line of n bytes
printf '\033*b0mw2w\252\125\f' > "$T/plain.prn"
"$BRDECODE" "$T/plain.prn" "$T/d" 2> /dev/null
[ "$(dump "$T/d-1.pbm")" = "P4 16 2
00 00 aa 55" ]

# HBP (the 730 filter): "@G", a 24-bit length and lines in the grammar of mode
# 1030 (one edit with the byte 0xaa, then an empty line), "@F" ends the page
printf '@PJL ENTER LANGUAGE = HBP\n@L\005@G\000\000\004\001\000\252\377@F@X' > "$T/hbp.prn"
"$BRDECODE" "$T/hbp.prn" "$T/e" 2> /dev/null
[ "$(dump "$T/e-1.pbm")" = "P4 8 2
aa 00" ]
