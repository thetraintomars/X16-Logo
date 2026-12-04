#!/usr/bin/env bash
# emu_smoke.sh <LOGO.PRG> [ram-kb]
# Boots the PRG in x16emu with KERNAL output echoed to stdout, waits for the
# self-test result, then closes the emulator. Optionally records a GIF of
# the screen when EMU_GIF=path.gif is set.
set -u
PRG="$1"
RAM="${2:-2048}"
X16EMU="${X16EMU:-x16emu}"
TIMEOUT="${EMU_TIMEOUT:-20}"

log=$(mktemp)
args=(-prg "$PRG" -run -echo -ram "$RAM" -warp)
[ -n "${EMU_GIF:-}" ] && args=(-prg "$PRG" -run -echo -ram "$RAM" -gif "$EMU_GIF")

"$X16EMU" "${args[@]}" >"$log" 2>&1 &
pid=$!

result=1
for _ in $(seq $((TIMEOUT * 4))); do
    if grep -q "SELFTEST PASS" "$log"; then result=0; break; fi
    if grep -q "SELFTEST FAIL" "$log"; then break; fi
    kill -0 "$pid" 2>/dev/null || break
    sleep 0.25
done
# Let the GIF capture a few seconds of the finished screen.
[ -n "${EMU_GIF:-}" ] && sleep 3

kill "$pid" 2>/dev/null
wait "$pid" 2>/dev/null

# The echo stream is PETSCII/ISO raw; show only printable lines.
tr -d '\000-\011\013-\037\177-\377' <"$log" | tr '\r' '\n' | grep -v '^$' | sed 's/^/  | /'
rm -f "$log"

if [ $result -eq 0 ]; then echo "emu smoke (${RAM} KB): PASS"; else echo "emu smoke (${RAM} KB): FAIL"; fi
exit $result
