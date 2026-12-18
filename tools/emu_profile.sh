#!/usr/bin/env bash
# emu_profile.sh PROG_A.lg PROG_B.lg [N]
# Instruction-level profile of the X16 build: runs both programs under
# x16emu -trace (LOGO_TEST_FILE build in build/x16test, `make
# emu-logo-test` first; for per-line results build it with -g:
#   make X16_DIR=build/x16test X16_EXTRA="-DLOGO_TEST_FILE -g" build/x16test/LOGO.PRG
# ) and
# prints per-function and per-source-line instruction counts of B minus A,
# divided by N; with ADDRS=path, also per instruction address of resident
# code (the disassembly is copied to path.dis). Typical use: A = "loop 0", B = "loop 50", N = 50 gives
# the cost of one iteration.  Traces are large (GBs); TMPDIR is used.
set -eu
A="$1"; B="$2"; N="${3:-1}"
DIR=build/x16test
X16EMU="${X16EMU:-x16emu}"
OBJDUMP="${OBJDUMP:-$HOME/opt/llvm-mos/bin/llvm-objdump}"
DWARFDUMP="${DWARFDUMP:-$(dirname "$OBJDUMP")/llvm-dwarfdump}"
W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT

"$OBJDUMP" -d --no-show-raw-insn "$DIR/LOGO.elf" > "$W/dis.txt"
"$DWARFDUMP" --debug-info "$DIR/LOGO.elf" > "$W/info.txt"
"$DWARFDUMP" --debug-line "$DIR/LOGO.elf" > "$W/line.txt"
grep -q '^0x' "$W/line.txt" ||
    echo "note: $DIR/LOGO.elf has no debug info, so no per-line results (make -B with -g, above)" >&2
awk '/^Disassembly of section/{sec=$4} /^[0-9a-f]+ <.*>:$/{a=$1; n=$2; gsub(/[<>:]/,"",n); print a, n, sec}' \
    "$W/dis.txt" > "$W/syms.txt"

for which in A B; do
    prog=$([ $which = A ] && echo "$A" || echo "$B")
    mkdir -p "$W/$which"
    cp "$DIR/LOGO.PRG" "$DIR/LOGO.BNK" "$W/$which/"
    # the library too: without it a program using ISEQ, PICK ... stops
    # at once with "I don't know how to", and B - A comes out near 0
    cp -R "$DIR/LOGOLIB" "$W/$which/"
    cp "$prog" "$W/$which/TEST.LG"
    "$X16EMU" -sound none -fsroot "$W/$which" -prg "$W/$which/LOGO.PRG" -run -echo iso -warp -trace \
        > "$W/$which.trace" 2>&1 &
    pid=$!
    # the test build ends by writing $EE to x16emu's debug port
    until grep -qi 'User debug 1: \$ee' "$W/$which.trace" 2>/dev/null; do
        kill -0 $pid 2>/dev/null || { echo "emulator exited early" >&2; exit 1; }
        sleep 1
    done
    kill $pid 2>/dev/null || true
    python3 tools/trace_profile.py "$W/syms.txt" "$W/$which.trace" > "$W/$which.f.json"
    python3 tools/trace_profile.py "$W/syms.txt" "$W/$which.trace" --lines "$W/info.txt" "$W/line.txt" > "$W/$which.l.json"
    if [ -n "${ADDRS:-}" ]; then
        python3 tools/trace_profile.py "$W/syms.txt" "$W/$which.trace" --addrs > "$W/$which.a.json"
        cp "$W/dis.txt" "${ADDRS}.dis"   # the disassembly, to read the addresses
    fi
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
