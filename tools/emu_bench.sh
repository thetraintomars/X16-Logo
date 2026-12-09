#!/usr/bin/env bash
# emu_bench.sh <dir-with-test-build> [bench.lg ...]
# Runs each benchmark at real X16 speed (no warp) and reports the time
# from @@BEGIN@@ to @@RAN@@, i.e. excluding boot, loading and the test
# build's screen checksum.
set -u
DIR="$1"
shift
X16EMU="${X16EMU:-x16emu}"
[ $# -eq 0 ] && set -- tests/bench/*.lg

now() { python3 -c 'import time; print(time.time())'; }

for t in "$@"; do
    cp "$t" "$DIR/TEST.LG"
    log=$(mktemp)
    "$X16EMU" -sound none -fsroot "$DIR" -prg "$DIR/LOGO.PRG" -run -echo iso >"$log" 2>&1 &
    pid=$!
    for _ in $(seq 3000); do   # give up after ~60 s (e.g. a broken build)
        grep -q "@@BEGIN@@" "$log" && break
        sleep 0.02
    done
    if ! grep -q "@@BEGIN@@" "$log"; then
        echo "$(basename "$t"): program never started"
        kill "$pid" 2>/dev/null; wait "$pid" 2>/dev/null; rm -f "$log"; continue
    fi
    t0=$(now)
    until grep -q "@@RAN@@" "$log" || ! kill -0 "$pid" 2>/dev/null; do sleep 0.02; done
    t1=$(now)
    kill "$pid" 2>/dev/null
    wait "$pid" 2>/dev/null
    out=$(tr '\r' '\n' <"$log" | sed -n '/@@BEGIN@@/,/@@RAN@@/p' | sed '1d;$d' | tail -1)
    printf '%-28s %7.2f s   -> %s\n' "$(basename "$t")" "$(python3 -c "print($t1 - $t0)")" "$out"
    rm -f "$log"
done
rm -f "$DIR/TEST.LG"
