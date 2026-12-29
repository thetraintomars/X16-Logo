#!/usr/bin/env bash
# test.sh OUT_DIR — sprite's tests. Part of x16-kit (MIT licence; see
# README.md). The host test (test/test_sprite.c) and the X16 example
# (example/show.c, in x16emu) run example/show.h, and both must print
# tests/show.expected: the same attribute bytes and images, and the
# same collisions (VERA's by pixels, the PC's by boxes: solid images).
# Then motion: test/test_motion.c and example/move.c run example/move.h,
# built twice (the kit's defaults, and MOVE_UP: Logo's y up and centred
# sprites), and all four must print tests/move.expected (move_up's is
# the same file's twin, for emutest's names); and a third time with
# MOVE_SIZED (each slot its sprite's size: X16 Forth's way), whose
# moves and extra ones must print tests/move_sized.expected.
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
mkdir -p "$1/card"
OUT=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here/example" -I"$here" -o "$OUT/test_sprite" \
    "$here/test/test_sprite.c" "$here/sprite.c"
"$OUT/test_sprite" | diff - "$here/example/tests/show.expected" && echo "test_sprite: the host gives the X16's results"
"$L/mos-cx16-clang" -Os -Wall -I"$here/example" -I"$here" -I"$here/../vsync" -o "$OUT/card/SHOW.PRG" \
    "$here/example/show.c" "$here/example/tasks.s" "$here/sprite.c" "$here/sprite_task.S" \
    "$here/../vsync/vsync.S" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/SHOW.PRG" \
    "$here/example/tests/show.in"
for v in "" MOVE_UP MOVE_SIZED; do
    d=${v:+-D$v}
    name=$(echo "move${v:+_${v#MOVE_}}" | tr A-Z a-z)
    expected=$name
    [ "$v" = MOVE_UP ] && expected=move
    ${CC:-cc} -std=c99 -Wall -Wextra -O2 $d -I"$here/example" -I"$here" -o "$OUT/test_$name" \
        "$here/test/test_motion.c" "$here/sprite.c" "$here/sprite_motion.c"
    "$OUT/test_$name" | diff - "$here/example/tests/$expected.expected" && echo "test_$name: the host gives the X16's results"
    up=$(echo "$name" | tr a-z A-Z)
    "$L/mos-cx16-clang" -Os -Wall $d -I"$here/example" -I"$here" -I"$here/../vsync" -o "$OUT/card/$up.PRG" \
        "$here/example/move.c" "$here/example/tasks.s" "$here/sprite.c" "$here/sprite_task.S" \
        "$here/sprite_motion.c" "$here/sprite_motion.S" "$here/../vsync/vsync.S" 2>/dev/null
    X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/$up.PRG" \
        "$here/example/tests/$name.in"
done
