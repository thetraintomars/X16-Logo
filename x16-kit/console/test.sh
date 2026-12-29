#!/usr/bin/env bash
# test.sh OUT_DIR — console's tests. Part of x16-kit (MIT licence; see
# README.md). The host test (test/test_console.c) and the X16 example
# (example/talk.c, in x16emu) run example/talk.h, and both must print
# tests/talk.expected: the same text map after the same output and keys
# (the X16's read back from VERA).
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
mkdir -p "$1/card"
OUT=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here/example" -I"$here" -o "$OUT/test_console" \
    "$here/test/test_console.c" "$here/console.c" "$here/console_text.c" "$here/console_host.c"
"$OUT/test_console" | diff - "$here/example/tests/talk.expected" && echo "test_console: the host gives the X16's results"
rm -f "$OUT/card/TALK.PRG"
"$L/mos-cx16-clang" -Os -Wall -I"$here/example" -I"$here" -o "$OUT/card/TALK.PRG" \
    "$here/example/talk.c" "$here/console.c" "$here/console_text.c" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/TALK.PRG" \
    "$here/example/tests/talk.in"
