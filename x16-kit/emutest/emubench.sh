#!/usr/bin/env bash
# emubench.sh CARD PROGRAM.PRG TEST...
# Times programs in x16emu at real X16 speed. Part of x16-kit (MIT
# licence; see README.md).
#
# For each TEST file: copies it onto the emulated SD card (the folder
# CARD) as TEST.IN, runs PROGRAM.PRG without warp, and prints the time
# from its @@BEGIN@@ line to its @@RAN@@ line (emutest.h), or to
# @@END@@ if it prints no @@RAN@@, and the last line it printed between
# them. Start-up and loading aren't counted. The time is measured on
# this computer's clock, so it is only as steady as x16emu's real-speed
# pacing: run twice, and compare results from the same computer.
#
# Settings: X16EMU=path, EMU_INPUT=NAME (default TEST.IN),
# EMU_TIMEOUT=S (default 600 a program), EMU_RAM=KB (default 2048).
set -u
if [ $# -lt 3 ]; then
    sed -n '2,3p' "$0" | sed 's/^# //' >&2
    exit 2
fi
CARD="$1"
PRG="$2"
shift 2
X16EMU="${X16EMU:-x16emu}"
INPUT="${EMU_INPUT:-TEST.IN}"
TIMEOUT="${EMU_TIMEOUT:-600}"
RAM="${EMU_RAM:-2048}"
bad=0

now() { python3 -c 'import time; print(time.time())'; }

for t in "$@"; do
    cp "$t" "$CARD/$INPUT"
    log=$(mktemp)
    "$X16EMU" -sound none -fsroot "$CARD" -prg "$PRG" -run -echo iso -ram "$RAM" >"$log" 2>&1 &
    pid=$!
    for _ in $(seq 3000); do   # give up after ~60 s (e.g. a broken build)
        grep -q "@@BEGIN@@" "$log" && break
        sleep 0.02
    done
    if ! grep -q "@@BEGIN@@" "$log"; then
        echo "$(basename "$t"): program never started"
        kill "$pid" 2>/dev/null; wait "$pid" 2>/dev/null; rm -f "$log"
        bad=1
        continue
    fi
    t0=$(now)
    end=$(( $(date +%s) + TIMEOUT ))
    until grep -q -e "@@RAN@@" -e "@@END@@" "$log" || ! kill -0 "$pid" 2>/dev/null \
            || [ "$(date +%s)" -ge "$end" ]; do
        sleep 0.02
    done
    t1=$(now)
    kill "$pid" 2>/dev/null
    wait "$pid" 2>/dev/null
    if ! grep -q -e "@@RAN@@" -e "@@END@@" "$log"; then
        echo "$(basename "$t"): no @@RAN@@ or @@END@@"
        bad=1
    else
        out=$(tr '\r' '\n' <"$log" | sed -n '/@@BEGIN@@/,/@@\(RAN\|END\)@@/p' | sed '1d;$d' \
              | grep -v '^@@.*@@$' | tail -1)
        printf '%-28s %7.2f s   -> %s\n' "$(basename "$t")" "$(python3 -c "print($t1 - $t0)")" "$out"
    fi
    rm -f "$log"
done
rm -f "$CARD/$INPUT"
exit $bad
