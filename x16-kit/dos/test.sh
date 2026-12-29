#!/usr/bin/env bash
# test.sh OUT_DIR — dos's tests. Part of x16-kit (MIT licence; see
# README.md). A folder of files is made twice, for the host test
# (test/test_dos.c, on dos_host.c) and on the card x16emu serves to the
# X16 example (example/look.c); both run example/look.h and must print
# tests/look.expected: the same statuses and the same listings.
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
fill() { # a folder of files and a folder in it
    rm -rf "$1/LIST" "$1/NEW"
    mkdir -p "$1/LIST/SUB"
    for f in A.TXT B1.TXT B22.TXT C.FS D.FS GONE.TXT SUB/INNER.TXT; do echo x > "$1/LIST/$f"; done
}
mkdir -p "$OUT/pc" "$OUT/card"
fill "$OUT/pc"
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here/example" -I"$here" -o "$OUT/test_dos" \
    "$here/test/test_dos.c" "$here/dos_host.c"
"$OUT/test_dos" "$OUT/pc" | diff - "$here/example/tests/look.expected" && echo "test_dos: the host gives the X16's results"
fill "$OUT/card"
rm -f "$OUT/card/LOOK.PRG"
"$L/mos-cx16-clang" -Os -Wall -I"$here/example" -I"$here" -o "$OUT/card/LOOK.PRG" \
    "$here/example/look.c" "$here/dos.c" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/LOOK.PRG" \
    "$here/example/tests/look.in"
