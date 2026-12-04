#!/usr/bin/env bash
# emu_bench.sh <dir-with-test-build> [bench.lg ...]
# Runs each benchmark at real X16 speed (no warp) and reports the time
# from @@BEGIN@@ to @@END@@, i.e. excluding boot and loading.
set -u
DIR="$1"
shift
X16EMU="${X16EMU:-x16emu}"
[ $# -eq 0 ] && set -- tests/bench/*.lg

now() { python3 -c 'import time; print(time.time())'; }

for t in "$@"; do
    cp "$t" "$DIR/TEST.LG"
    log=$(mktemp)
    "$X16EMU" -fsroot "$DIR" -prg "$DIR/LOGO.PRG" -run -echo iso >"$log" 2>&1 &
    pid=$!
    until grep -q "@@BEGIN@@" "$log"; do sleep 0.02; done
    t0=$(now)
    until grep -q "@@END@@" "$log" || ! kill -0 "$pid" 2>/dev/null; do sleep 0.02; done
    t1=$(now)
    kill "$pid" 2>/dev/null
    wait "$pid" 2>/dev/null
    out=$(tr '\r' '\n' <"$log" | sed -n '/@@BEGIN@@/,/@@END@@/p' | sed '1d;$d' | tail -1)
    printf '%-28s %7.2f s   -> %s\n' "$(basename "$t")" "$(python3 -c "print($t1 - $t0)")" "$out"
    rm -f "$log"
done
rm -f "$DIR/TEST.LG"
