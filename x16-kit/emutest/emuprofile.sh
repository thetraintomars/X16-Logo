#!/usr/bin/env bash
# emuprofile.sh PROGRAM.elf CARD PROGRAM.PRG A B [N]
# An instruction-level profile of an llvm-mos program in x16emu. Part of
# x16-kit (MIT licence; see README.md).
#
# Runs PROGRAM.PRG twice under x16emu -trace, with input A and then B
# copied onto a copy of the emulated SD card (the folder CARD) as
# TEST.IN, and prints the instructions run per function and per source
# line in B minus A, divided by N: with A = "loop 0 times" and B = "loop
# 50 times", N = 50 gives the cost of one time round. Only what runs
# between @@BEGIN@@ and @@END@@ counts (emutest.h), and each run stops
# at emutest_end's "User debug 1: $EE". PROGRAM.elf is the linked
# program (llvm-mos writes it beside the PRG as PROGRAM.PRG.elf, or
# with -o x.elf): build it with -g for the per-line results. Code in
# banked RAM is counted per bank, from sections named .bankN... .
#
# Settings: X16EMU=path, EMU_INPUT=NAME (default TEST.IN), TOP=N lines
# of each table (default 25), ADDRS=path also counts resident code per
# instruction address (the disassembly is copied to path.dis),
# OBJDUMP=llvm-objdump's path (default ~/opt/llvm-mos/bin/llvm-objdump).
# Traces are large (GBs): they go in TMPDIR, and are deleted after.
set -eu
if [ $# -lt 5 ]; then
    sed -n '2,3p' "$0" | sed 's/^# //' >&2
    exit 2
fi
ELF="$1"; CARD="$2"; PRG="$3"; A="$4"; B="$5"; N="${6:-1}"
X16EMU="${X16EMU:-x16emu}"
INPUT="${EMU_INPUT:-TEST.IN}"
OBJDUMP="${OBJDUMP:-$HOME/opt/llvm-mos/bin/llvm-objdump}"
DWARFDUMP="${DWARFDUMP:-$(dirname "$OBJDUMP")/llvm-dwarfdump}"
here=$(cd "$(dirname "$0")" && pwd)
W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT

"$OBJDUMP" -d --no-show-raw-insn "$ELF" > "$W/dis.txt"
"$DWARFDUMP" --debug-info "$ELF" > "$W/info.txt"
"$DWARFDUMP" --debug-line "$ELF" > "$W/line.txt"
grep -q '^0x' "$W/line.txt" ||
    echo "note: $ELF has no debug info, so no per-line results (build with -g)" >&2
awk '/^Disassembly of section/{sec=$4} /^[0-9a-f]+ <.*>:$/{a=$1; n=$2; gsub(/[<>:]/,"",n); print a, n, sec}' \
    "$W/dis.txt" > "$W/syms.txt"

for which in A B; do
    prog=$([ $which = A ] && echo "$A" || echo "$B")
    cp -R "$CARD/." "$W/$which"
    cp "$PRG" "$W/$which/"
    cp "$prog" "$W/$which/$INPUT"
    "$X16EMU" -sound none -fsroot "$W/$which" -prg "$W/$which/$(basename "$PRG")" -run -echo iso \
        -warp -trace > "$W/$which.trace" 2>&1 &
    pid=$!
    until grep -qi 'User debug 1: \$ee' "$W/$which.trace" 2>/dev/null; do
        kill -0 $pid 2>/dev/null || { echo "emulator exited early" >&2; exit 1; }
        sleep 1
    done
    kill $pid 2>/dev/null || true
    python3 "$here/trace_profile.py" "$W/syms.txt" "$W/$which.trace" > "$W/$which.f.json"
    python3 "$here/trace_profile.py" "$W/syms.txt" "$W/$which.trace" --lines "$W/info.txt" "$W/line.txt" > "$W/$which.l.json"
    if [ -n "${ADDRS:-}" ]; then
        python3 "$here/trace_profile.py" "$W/syms.txt" "$W/$which.trace" --addrs > "$W/$which.a.json"
        cp "$W/dis.txt" "${ADDRS}.dis"   # the disassembly, to read the addresses
    fi
    rm -f "$W/$which.trace"
done

python3 - "$W" "$N" <<'PY'
import json, os, sys
w, n = sys.argv[1], int(sys.argv[2])
for kind in ("f", "l") + (("a",) if os.path.exists(f"{w}/A.a.json") else ()):
    a = json.load(open(f"{w}/A.{kind}.json")); b = json.load(open(f"{w}/B.{kind}.json"))
    d = {k: b.get(k, 0) - a.get(k, 0) for k in set(a) | set(b)}
    tot = sum(d.values())
    print({"f": "per function", "l": "per source line", "a": "per address"}[kind] + f": {tot / n:.0f} instructions")
    for k, v in sorted(d.items(), key=lambda x: -x[1])[:int(os.environ.get("TOP", "25"))]:
        print(f"{v / n:9.0f} {100 * v / tot:5.1f}%  {k}")
    print()
PY
