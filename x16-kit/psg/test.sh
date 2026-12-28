#!/usr/bin/env bash
# test.sh OUT_DIR — psg's tests. Part of x16-kit (MIT licence; see
# README.md). The host test (test/test_psg.c) plays example/sounds.h's
# tones on the PC, the queue and the voices a tick at a time; the X16 example
# (example/beep.c) the same in x16emu, the queue by the 60 Hz task
# (x16-kit/vsync); both must print tests/beep.expected.
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
OUT="$1"
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
mkdir -p "$OUT/card"
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here" -DPSG_CHECKSUM -o "$OUT/test_psg" \
    "$here/test/test_psg.c" "$here/psg_host.c"
"$OUT/test_psg" | diff - "$here/example/tests/beep.expected" && echo "test_psg: the host gives the X16's results"
"$L/mos-cx16-clang" -Os -Wall -I"$here" -I"$here/../vsync" -DPSG_CHECKSUM -o "$OUT/card/BEEP.PRG" \
    "$here/example/beep.c" "$here/example/tasks.s" "$here/psg.c" "$here/psg_res.c" \
    "$here/psg_voices.c" "$here/psg_task.S" "$here/psg_vtask.S" "$here/../vsync/vsync.S" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/BEEP.PRG" \
    "$here/example/tests/beep.in"
