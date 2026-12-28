#!/usr/bin/env bash
# test.sh OUT_DIR — song's tests. Part of x16-kit (MIT licence; see
# README.md). The host test (test/test_song.c) and the X16 example
# (example/play.c, in x16emu, with the 60 Hz tasks on x16-kit/vsync and
# x16-kit/psg's and fm's voices) play example/tunes.h, and both must
# print tests/play.expected: the same levels frame by frame.
# Settings: CC (default cc), LLVM_MOS (default ~/opt/llvm-mos), X16EMU.
set -eu
OUT="$1"
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
psg="$here/../psg"
fm="$here/../fm"
vs="$here/../vsync"
mkdir -p "$OUT/card"
${CC:-cc} -std=c99 -Wall -Wextra -O2 -I"$here" -I"$psg" -I"$fm" -DPSG_CHECKSUM -DFM_CHECKSUM \
    -o "$OUT/test_song" "$here/test/test_song.c" "$here/song.c" "$here/song_kit.c" \
    "$here/song_host.c" "$psg/psg_host.c" "$fm/fm_host.c"
"$OUT/test_song" | diff - "$here/example/tests/play.expected" && echo "test_song: the host gives the X16's results"
"$L/mos-cx16-clang" -Os -Wall -I"$here" -I"$psg" -I"$fm" -I"$vs" -DPSG_CHECKSUM -DFM_CHECKSUM \
    -o "$OUT/card/PLAY.PRG" "$here/example/play.c" "$here/example/tasks.s" \
    "$here/song.c" "$here/song_kit.c" "$here/song_task.S" "$here/song_events.S" \
    "$psg/psg.c" "$psg/psg_res.c" "$psg/psg_voices.c" "$psg/psg_vtask.S" \
    "$fm/fm.c" "$fm/fmv.c" "$fm/fmv_lfo.c" "$fm/fmv_rom.S" "$fm/fmv_task.S" "$fm/fm_rom.S" \
    "$vs/vsync.S" 2>/dev/null
X16EMU="${X16EMU:-x16emu}" "$here/../emutest/emutest.sh" "$OUT/card" "$OUT/card/PLAY.PRG" \
    "$here/example/tests/play.in"
