#!/usr/bin/env bash
# test.sh OUT_DIR — turtle's tests. Part of x16-kit (MIT licence; see
# README.md). The host test (test/test_turtle.c) and the X16 example
# (example/walk.c, in x16emu) draw example/drawings.h's pictures with the
# turtle on x16-kit/gfx, and both must print tests/walk.expected: the
# same checksums and the same places.
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
OUT="$1"
here=$(cd "$(dirname "$0")" && pwd)
gfx="$here/../gfx"
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
mkdir -p "$OUT/card"
GFX=("$gfx/gfx.c" "$gfx/gfx_lores.c" "$gfx/gfx_xor.c" "$gfx/gfx_hires.c")
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here" -I"$gfx" -o "$OUT/test_turtle" \
    "$here/test/test_turtle.c" "$here/turtle.c" "$here/turtle_lines.c" "${GFX[@]}" "$gfx/gfx_host.c"
"$OUT/test_turtle" | diff - "$here/example/tests/walk.expected" && echo "test_turtle: the host gives the X16's results"
"$L/mos-cx16-clang" -Os -Wall -I"$here" -I"$gfx" -o "$OUT/card/WALK.PRG" \
    "$here/example/walk.c" "$here/turtle.c" "$here/turtle_lines.c" "${GFX[@]}" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/WALK.PRG" \
    "$here/example/tests/walk.in"
