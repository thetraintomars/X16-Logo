#!/usr/bin/env bash
# ucb_compare.sh <host-binary> [test.lg ...]
# Runs Logo test files through X16 Logo's host build and through Berkeley
# Logo (UCBLogo, the reference dialect) and shows where the output differs.
# Without files it compares every tests/*.lg that doesn't use turtle
# graphics (the reference is built without graphics).
#
# UCBLOGO names the reference interpreter (default: ucblogo on PATH); see
# docs/UCBLOGO.md for how it was built. Differences are expected in places
# (error wording, deliberate departures); this tool is for finding them,
# not a pass/fail test.
set -u
BIN="$1"
shift
UCB="${UCBLOGO:-ucblogo}"
if ! command -v "$UCB" >/dev/null; then
    echo "UCBLogo not found (set UCBLOGO=/path/to/ucblogo)"; exit 2
fi
if [ $# -eq 0 ]; then
    set -- $(grep -L -i -E '^\s*(fd|forward|bk|back|lt|rt|left|right|home|cs|setxy|setpos|seth|setheading|pu|pd|wrap|window|fence|st|ht|pos)\b' tests/*.lg)
fi
same=0; diff=0
for t in "$@"; do
    # the reference prints a banner first and a goodbye at end of input
    # (a time limit: tests that recurse until X16 Logo's stack overflows
    # run for a very long time in UCBLogo)
    ref=$(perl -e 'alarm shift; exec @ARGV' "${UCB_TIMEOUT:-20}" "$UCB" <"$t" 2>&1 | sed -e '1s/^.*Welcome to Berkeley Logo.*$//' -e '1{/^$/d;}' \
          | sed -e '/^Thank you for using Logo\.$/d' -e '/^Have a nice day\.$/d')
    ours=$("$BIN" <"$t" 2>&1)
    if [ "$ref" = "$ours" ]; then
        echo "same  $t"; same=$((same + 1))
    else
        echo "DIFF  $t   (- UCBLogo, + X16 Logo)"; diff=$((diff + 1))
        diff <(echo "$ref") <(echo "$ours") | grep '^[<>]' | sed -e 's/^</      -/' -e 's/^>/      +/'
    fi
done
echo "$same same, $diff differ"
