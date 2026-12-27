#!/usr/bin/env bash
# build.sh OUT_DIR [extra compiler flags]
# Builds the example: links the program with example.ld, cuts the two
# banks out of the linked program, packs them into OUT_DIR/BANKS.BNK and
# checks the banking rules. LLVM_MOS: llvm-mos's folder (default
# ~/opt/llvm-mos).
set -eu
OUT="$1"
shift
here=$(cd "$(dirname "$0")" && pwd)
L="${LLVM_MOS:-$HOME/opt/llvm-mos}/bin"
mkdir -p "$OUT"
"$L/mos-cx16-clang" -Os -flto "$@" -T "$here/example.ld" -o "$OUT/EXAMPLE.PRG" \
    "$here/main.c" "$here/far.c" "$here/maths.c" "$here/words.c"
for b in 1 2; do
    "$L/llvm-objcopy" -O binary --only-section=.bank$b "$OUT/EXAMPLE.PRG.elf" "$OUT/bank$b.bin"
done
python3 "$here/../pack_banks.py" --id EX "$OUT/BANKS.BNK" 1 "$OUT/bank1.bin" "$OUT/bank2.bin"
python3 "$here/../check_banks.py" "$L/llvm-objdump" "$OUT/EXAMPLE.PRG.elf" "$here/banks_config.py"
