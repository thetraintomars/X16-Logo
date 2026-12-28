#!/usr/bin/env bash
# test.sh OUT_DIR — input's tests. Part of x16-kit (MIT licence; see
# README.md). The host test (test/test_input.c) and the X16 example
# (example/look.c, in x16emu, with the 60 Hz task on x16-kit/vsync) run
# example/look.h, and both must print tests/look.expected.
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
OUT="$1"
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
mkdir -p "$OUT/card"
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here" -o "$OUT/test_input" \
    "$here/test/test_input.c" "$here/input_host.c"
"$OUT/test_input" | diff - "$here/example/tests/look.expected" && echo "test_input: the host gives the X16's results"
"$L/mos-cx16-clang" -Os -Wall -I"$here" -I"$here/../vsync" -o "$OUT/card/LOOK.PRG" \
    "$here/example/look.c" "$here/example/tasks.s" "$here/input.c" "$here/input_task.S" \
    "$here/../vsync/vsync.S" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/LOOK.PRG" \
    "$here/example/tests/look.in"
