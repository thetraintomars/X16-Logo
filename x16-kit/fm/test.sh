#!/usr/bin/env bash
# test.sh OUT_DIR — fm's tests. Part of x16-kit (MIT licence; see
# README.md). The host test (test/test_fm.c) and the X16 example
# (example/tune.c, in x16emu, with the ROM's player and the 60 Hz tasks)
# run example/tune.h (the queue, then the voices), and both must print tests/tune.expected.
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
OUT="$1"
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
mkdir -p "$OUT/card"
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here" -DFM_CHECKSUM -o "$OUT/test_fm" \
    "$here/test/test_fm.c" "$here/fm_host.c"
"$OUT/test_fm" | diff - "$here/example/tests/tune.expected" && echo "test_fm: the host gives the X16's results"
"$L/mos-cx16-clang" -Os -Wall -I"$here" -I"$here/../vsync" -DFM_CHECKSUM -o "$OUT/card/TUNE.PRG" \
    "$here/example/tune.c" "$here/example/tasks.s" "$here/fm.c" "$here/fm_rom.S" \
    "$here/fm_task.S" "$here/fmv.c" "$here/fmv_lfo.c" "$here/fmv_rom.S" "$here/fmv_task.S" "$here/../vsync/vsync.S" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/TUNE.PRG" \
    "$here/example/tests/tune.in"
