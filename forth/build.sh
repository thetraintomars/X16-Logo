#!/usr/bin/env bash
# build.sh OUT_DIR [extra compiler flags]
# Builds the Forth prototype: OUT_DIR/FORTH.PRG and FORTH.BNK (banks
# 1-6), then checks the banking rules. -DFORTH_TEST_FILE makes the
# build that reads TEST.IN, for the emulator tests and benchmarks.
set -eu
OUT="$1"
shift
here=$(cd "$(dirname "$0")" && pwd)
kit="$here/../x16-kit/banks"
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
mkdir -p "$OUT"
"$L/mos-cx16-clang" -Os -flto -mreserve-zp=82 -I "$here/src" "$@" -T "$here/src/forth.ld" \
    -o "$OUT/FORTH.PRG" "$here/src/main.c" "$here/src/sys.c" "$here/src/sys2.c" "$here/src/sys3.c" "$here/src/sys4.c" "$here/src/sys5.c" \
    "$here/src/resident.s" "$here/src/kernel.s" "$here/../x16-kit/banks/far_tramp.s"
for b in 1 2 3 4 5 6; do
    "$L/llvm-objcopy" -O binary --only-section=.bank$b "$OUT/FORTH.PRG.elf" "$OUT/bank$b.bin"
done
python3 "$kit/pack_banks.py" --id FO "$OUT/FORTH.BNK" 1 "$OUT/bank1.bin" "$OUT/bank2.bin" "$OUT/bank3.bin" "$OUT/bank4.bin" "$OUT/bank5.bin" "$OUT/bank6.bin"
python3 "$kit/check_banks.py" "$L/llvm-objdump" "$OUT/FORTH.PRG.elf" "$here/banks_config.py"
