#!/usr/bin/env bash
# emu_logo_test.sh <dir-with-test-build>
# Runs each tests/*.lg on the X16 emulator using the LOGO_TEST_FILE build
# (which reads TEST.LG instead of the keyboard and prints @@BEGIN@@ /
# @@END@@ around the session), and diffs the echoed output with the same
# .expected files the host build uses.
#
#   TESTS="tests/gc.lg"   run selected tests
#   EMU_RAM=512           machine size in KB (default 2048)
#   EMU_TIMEOUT=180       seconds per test
set -u
DIR="$1"
X16EMU="${X16EMU:-x16emu}"
RAM="${EMU_RAM:-2048}"
TIMEOUT="${EMU_TIMEOUT:-180}"
pass=0
fail=0

for t in ${TESTS:-tests/*.lg}; do
    exp="${t%.lg}.expected"
    cp "$t" "$DIR/TEST.LG"
    log=$(mktemp)
    start=$(date +%s)
    "$X16EMU" -fsroot "$DIR" -prg "$DIR/LOGO.PRG" -run -echo iso -warp -ram "$RAM" \
        >"$log" 2>&1 &
    pid=$!
    for _ in $(seq $((TIMEOUT * 4))); do
        grep -q "@@END@@" "$log" && break
        kill -0 "$pid" 2>/dev/null || break
        sleep 0.25
    done
    kill "$pid" 2>/dev/null
    wait "$pid" 2>/dev/null
    secs=$(( $(date +%s) - start ))

    got=$(tr '\r' '\n' <"$log" | sed -n '/@@BEGIN@@/,/@@END@@/p' | sed '1d;$d' \
          | grep -v -e '^@@RAN@@$' -e '^@@CSTACK ')
    # deepest C soft-stack use during the run (test build, src/main.c)
    cstk=$(tr '\r' '\n' <"$log" | sed -n 's/^@@CSTACK \([0-9]*\) OF \([0-9]*\) HW \([0-9]*\)@@$/, C stack \1 of \2, 6502 stack \3 of 256/p')
    if ! grep -q "@@END@@" "$log"; then
        echo "FAIL  $t (no @@END@@ after ${secs}s)"
        tr '\r' '\n' <"$log" | tail -5 | sed 's/^/      /'
        fail=$((fail + 1))
    elif diff -u "$exp" <(printf '%s\n' "$got") >"$log.diff"; then
        echo "ok    $t (${secs}s, ${RAM} KB${cstk})"
        pass=$((pass + 1))
    else
        echo "FAIL  $t"
        sed 's/^/      /' "$log.diff"
        fail=$((fail + 1))
    fi
    rm -f "$log" "$log.diff"
done
rm -f "$DIR/TEST.LG"

echo "emulator: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
