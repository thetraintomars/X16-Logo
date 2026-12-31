#!/usr/bin/env bash
# run_tests.sh <host-binary>
# Runs the host build against the test suite.
#  - tests/smoke: the self-test must print "SELFTEST PASS" with 2 MB and 512 KB.
#  - tests/*.lg + *.expected: golden-output Logo tests (from Step 2 onward).
set -u
BIN="$1"
fail=0
pass=0

check_smoke() {
    local banks="$1"
    local out
    out=$(LOGO_BANKS="$banks" "$BIN" --selftest </dev/null 2>&1)
    if grep -q "SELFTEST PASS" <<<"$out"; then
        echo "ok    smoke (banks=$banks)"
        pass=$((pass + 1))
    else
        echo "FAIL  smoke (banks=$banks)"
        echo "$out" | sed 's/^/      /'
        fail=$((fail + 1))
    fi
}

check_smoke 256
check_smoke 64

# the Logo library for the tests: lib/LOGOLIB plus the fixtures in
# tests/LOGOLIB (tests/autoload.lg), as the emulator build gets them
FSROOT=$(mktemp -d)
trap 'rm -rf "$FSROOT"' EXIT
mkdir -p "$FSROOT/LOGOLIB"
cp lib/LOGOLIB/*.LG lib/LOGOLIB/INDEX.TXT lib/LOGOLIB/HELP.TXT lib/LOGOLIB/HELP.IDX tests/LOGOLIB/*.LG tests/LOGOLIB/*.CFG "$FSROOT/LOGOLIB/" 2>/dev/null
export LOGO_FSROOT="$FSROOT"
# AddressSanitizer: also catch use of a function's stack after it has
# returned (a pointer to a local kept past a longjmp did this once)
export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_stack_use_after_return=1}"

# The STOP key (Ctrl+C, SIGINT on the host) stops a running program, even
# inside CATCH "ERROR and FOREVER [], and the next lines still run.
check_interrupt() {
    local name="$1" prog="$2" want="$3" then="${4:-print \"after\n}" out
    out=$("$BIN" < <(printf '%b' "$prog"; sleep 2; printf '%b' "$then") 2>&1 &
          pid=$!; sleep 1; kill -INT "$pid"; wait "$pid")
    if [ "$out" = "$(printf '%b' "$want")" ]; then
        echo "ok    interrupt: $name"
        pass=$((pass + 1))
    else
        echo "FAIL  interrupt: $name"
        echo "$out" | sed 's/^/      /'
        fail=$((fail + 1))
    fi
}
check_interrupt "procedure" 'to spin\nforever [make "x 1]\nend\nspin\n' \
    'spin defined\nStopping...  in spin\n[forever [make "x 1]]\nafter'
check_interrupt "catch error" 'to spin\nforever [make "x 1]\nend\ncatch "error [spin]\n' \
    'spin defined\nStopping...  in spin\n[forever [make "x 1]]\nafter'
check_interrupt "forever []" 'forever []\n' 'Stopping...\nafter'
# STOP also ends every WHEN handler and stops moving turtles
check_interrupt "clears whens" 'when [every 2] [make "n 1]\nsetspeed 50\nforever [make "x 1]\n' \
    'Stopping...\n[] 0' 'print (list whens speed)\n'

shopt -s nullglob
# tests/sdcard/: long file names, which x16emu's -fsroot card can't take
# (make emu-sdcard-test runs them on the ROM's own DOS); the host can
for t in tests/*.lg tests/sdcard/*.lg; do
    exp="${t%.lg}.expected"
    [ -f "$exp" ] || { echo "skip  $t (no .expected)"; continue; }
    # a first line "; env: NAME=value ..." sets them for that test (host
    # only: tools/emu_logo_test.sh skips it)
    envs=$(sed -n '1s/^; env: //p' "$t")
    if diff -u "$exp" <(env LOGO_SCREENSUM=1 $envs "$BIN" <"$t" 2>&1) >/tmp/x16logo_diff.$$; then
        echo "ok    $t"
        pass=$((pass + 1))
    else
        echo "FAIL  $t"
        sed 's/^/      /' /tmp/x16logo_diff.$$
        fail=$((fail + 1))
    fi
    rm -f /tmp/x16logo_diff.$$
done

echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
