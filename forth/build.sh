#!/usr/bin/env bash
# build.sh OUT_DIR [extra compiler flags]
# Builds the Forth prototype: OUT_DIR/FORTH.PRG and FORTH.BNK (banks
# 1-19; 12 is the turtle's images, x16-kit/turtle's TURTLES.BIN), then checks the banking rules,
# and copies HELP's files (forth/help/FHELP.TXT, FHELP.IDX) beside them. -DFORTH_TEST_FILE makes the
# build that reads TEST.IN, for the emulator tests and benchmarks.
set -eu
OUT="$1"
shift
here=$(cd "$(dirname "$0")" && pwd)
kit="$here/../x16-kit/banks"
gfx="$here/../x16-kit/gfx"
psg="$here/../x16-kit/psg"
fm="$here/../x16-kit/fm"
vs="$here/../x16-kit/vsync"
song="$here/../x16-kit/song"
input="$here/../x16-kit/input"
turtle="$here/../x16-kit/turtle"
sprite="$here/../x16-kit/sprite"
edit="$here/../x16-kit/edit"
console="$here/../x16-kit/console"
dos="$here/../x16-kit/dos"
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
mkdir -p "$OUT"
"$L/mos-cx16-clang" -Os -flto -mreserve-zp=83 -I "$here/src" -I "$gfx" -I "$psg" -I "$fm" -I "$vs" -I "$song" -I "$input" -I "$turtle" -I "$sprite" -I "$edit" -I "$console" -I "$dos" "$@" -T "$here/src/forth.ld" \
    -o "$OUT/FORTH.PRG" "$here/src/fcore.c" "$here/src/fmain.c" "$here/src/sys.c" "$here/src/sys2.c" "$here/src/sys3.c" "$here/src/sys4.c" "$here/src/sys5.c" "$here/src/sys6.c" "$here/src/sys8.c" "$here/src/sys9.c" "$here/src/sys11.c" "$here/src/sys16.c" "$here/src/tmotion.c" "$here/src/turtle13.c" "$here/src/dos17.c" "$here/src/far17.c" "$here/src/gfx13.c" "$here/src/sprite9.c" "$here/src/edit18.c" "$here/src/hdr18.c" \
    "$gfx/gfx.c" "$gfx/gfx_lores.c" "$gfx/gfx_xor.c" "$gfx/gfx_fill.c" "$gfx/gfx_flood.c" "$gfx/gfx_text.c" "$gfx/gfx_poly.c" "$gfx/gfx_hires.c" \
    "$psg/psg.c" "$psg/psg_res.c" "$psg/psg_voices.c" "$psg/psg_task.S" "$psg/psg_vtask.S" \
    "$fm/fm.c" "$fm/fm_bgtext.c" "$fm/fmv.c" "$fm/fmv_lfo.c" "$fm/fm_rom.S" "$fm/fm_task.S" \
    "$fm/fmv_rom.S" "$fm/fmv_task.S" "$vs/vsync.S" "$here/src/vstasks.s" \
    "$song/song.c" "$song/song_kit.c" "$song/song_drums.c" "$song/song_task.S" "$song/song_events.S" \
    "$input/input.c" "$input/input_task.S" \
    "$turtle/turtle.c" "$turtle/turtle_lines.c" "$turtle/turtle_sprite.c" "$turtle/turtle_many.c" "$sprite/sprite.c" \
    "$sprite/sprite_task.S" "$sprite/sprite_motion.c" "$sprite/sprite_motion.S" \
    "$edit/edit.c" "$edit/edit_buf.c" "$edit/edit_screen.c" \
    "$console/console.c" "$console/console_text.c" "$here/src/fcon.c" "$here/src/fbank.c" "$dos/dos.c" \
    "$here/src/resident.s" "$here/src/fx16.s" "$here/src/kernel.s" "$here/../x16-kit/banks/far_tramp.s"
for b in 1 2 3 4 5 6 7 8 9 10 11 13 14 15 16 17 18 19; do
    "$L/llvm-objcopy" -O binary --only-section=.bank$b "$OUT/FORTH.PRG.elf" "$OUT/bank$b.bin"
done
python3 "$kit/pack_banks.py" --id FO "$OUT/FORTH.BNK" 1 "$OUT/bank1.bin" "$OUT/bank2.bin" "$OUT/bank3.bin" "$OUT/bank4.bin" "$OUT/bank5.bin" "$OUT/bank6.bin" \
    "$OUT/bank7.bin" "$OUT/bank8.bin" "$OUT/bank9.bin" "$OUT/bank10.bin" "$OUT/bank11.bin" \
    "$here/../x16-kit/turtle/sprites/TURTLES.BIN" "$OUT/bank13.bin" "$OUT/bank14.bin" "$OUT/bank15.bin" "$OUT/bank16.bin" "$OUT/bank17.bin" "$OUT/bank18.bin" "$OUT/bank19.bin"
python3 "$kit/check_banks.py" "$L/llvm-objdump" "$OUT/FORTH.PRG.elf" "$here/banks_config.py"
# HELP's files beside FORTH.PRG (tools/make_help.py --forth makes them)
cp "$here/help/FHELP.TXT" "$here/help/FHELP.IDX" "$OUT/"
