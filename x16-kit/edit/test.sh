#!/usr/bin/env bash
# test.sh OUT_DIR — edit's tests. Part of x16-kit (MIT licence; see
# README.md). The host test (test/test_edit.c) and the X16 example
# (example/write.c, in x16emu) run example/write.h, and both must print
# tests/write.expected: the same text after the same keys, and the same
# screen rows (the X16's read back from VERA).
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
mkdir -p "$1/card"
OUT=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here/example" -I"$here" -o "$OUT/test_edit" \
    "$here/test/test_edit.c" "$here/edit.c" "$here/edit_buf.c" "$here/edit_screen_host.c"
"$OUT/test_edit" | diff - "$here/example/tests/write.expected" && echo "test_edit: the host gives the X16's results"
rm -f "$OUT/card/WRITE.PRG"
"$L/mos-cx16-clang" -Os -Wall -I"$here/example" -I"$here" -o "$OUT/card/WRITE.PRG" \
    "$here/example/write.c" "$here/edit.c" "$here/edit_buf.c" "$here/edit_screen.c" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/WRITE.PRG" \
    "$here/example/tests/write.in"
