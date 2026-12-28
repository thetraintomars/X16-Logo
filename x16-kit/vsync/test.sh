#!/usr/bin/env bash
# test.sh OUT_DIR — vsync's test: builds example/ and runs it in x16emu,
# which compares its output with tests/count.expected. Part of x16-kit
# (MIT licence; see README.md). Settings: LLVM_MOS (default
# ~/opt/llvm-mos), X16EMU.
set -eu
OUT="$1"
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
mkdir -p "$OUT/card"
"$L/mos-cx16-clang" -Os -Wall -I"$here" -o "$OUT/card/COUNT.PRG" \
    "$here/example/count.c" "$here/example/tasks.s" "$here/vsync.S" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/COUNT.PRG" \
    "$here/example/tests/count.in"
