#!/usr/bin/env bash
# test.sh OUT_DIR — turtle's tests. Part of x16-kit (MIT licence; see
# README.md). The host test (test/test_turtle.c) and the X16 example
# (example/walk.c, in x16emu) draw example/drawings.h's pictures with the
# turtle on x16-kit/gfx, and both must print tests/walk.expected: the
# same checksums and the same places. Then the sprites and several
# turtles: test/test_flock.c and example/flock.c (example/flock.h, with
# the hook in example/many/turtle_config.h), tests/flock.expected.
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
mkdir -p "$1/card"
OUT=$(cd "$1" && pwd) # absolute: the flock build runs from here (for its .incbin)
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

# the sprites and several turtles
MANY=("$here/turtle.c" "$here/turtle_lines.c" "$here/turtle_many.c")
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here/example/many" -I"$here" -I"$gfx" -I"$here/../sprite" -o "$OUT/test_flock" \
    "$here/test/test_flock.c" "${MANY[@]}" "$here/turtle_sprite_host.c" "${GFX[@]}" "$gfx/gfx_host.c"
"$OUT/test_flock" | diff - "$here/example/tests/flock.expected" && echo "test_flock: the host gives the X16's results"
(cd "$here" && "$L/mos-cx16-clang" -Os -Wall -I"$here/example/many" -I"$here" -I"$gfx" -I"$here/../sprite" \
    -o "$OUT/card/FLOCK.PRG" example/flock.c example/images.s "${MANY[@]}" "$here/turtle_sprite.c" "$here/../sprite/sprite.c" \
    "${GFX[@]}" 2>/dev/null)
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/FLOCK.PRG" \
    "$here/example/tests/flock.in"
