#!/usr/bin/env bash
# test.sh OUT_DIR — gfx's tests. Part of x16-kit (MIT licence; see
# README.md). The host test (test/test_gfx.c) draws example/pictures.h's
# pictures on the PC and checks gfx's behaviour; the X16 example
# (example/draw.c) draws the same pictures in x16emu; both must print
# the same checksums, tests/draw.expected's.
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
OUT="$1"
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
SRC=("$here/gfx.c" "$here/gfx_lores.c" "$here/gfx_xor.c" "$here/gfx_fill.c" "$here/gfx_flood.c" "$here/gfx_text.c" "$here/gfx_poly.c" "$here/gfx_hires.c" "$here/gfx_host.c")
mkdir -p "$OUT/card"
# the host: its checks, and its checksums against the X16's expected ones
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here" -DGFX_FILL -o "$OUT/test_gfx" \
    "$here/test/test_gfx.c" "${SRC[@]}"
"$OUT/test_gfx" > "$OUT/host.out"
tail -1 "$OUT/host.out"
head -8 "$OUT/host.out" | diff - "$here/example/tests/draw.expected" \
    && echo "test_gfx: the host's checksums are the X16's"
# the X16, in the emulator
"$L/mos-cx16-clang" -Os -Wall -I"$here" -DGFX_FILL -o "$OUT/card/DRAW.PRG" \
    "$here/example/draw.c" "${SRC[@]}" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/DRAW.PRG" \
    "$here/example/tests/draw.in"
