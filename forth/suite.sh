#!/usr/bin/env bash
# forth/suite.sh BUILD_DIR
# Runs the Forth 2012 test suite (Gerry Jackson's, with John Hayes's
# tester) on the Forth prototype in x16emu, and prints its report.
#
# The suite isn't kept in this repository: some of its files have a
# notice that allows copying but says nothing of changes, and one
# (utilities.fth) has no licence statement at all (checked 2026-12-28,
# docs/THIRD_PARTY.md). So it is downloaded, from a fixed commit, into
# tmp/ (not committed), each time it is missing.
#
# BUILD_DIR holds FORTH.PRG and FORTH.BNK built with -DFORTH_TEST_FILE
# (make forth-test builds them). The files go on the card, and TEST.IN
# INCLUDEs them in runtests.fth's order, as runtests.fth does. The whole
# output is left in BUILD_DIR/suite.out.
#
# Settings: X16EMU=path, EMU_RAM=KB (default 2048).
set -eu
BUILD="$1"
here=$(cd "$(dirname "$0")" && pwd)
root="$here/.."
COMMIT=4c87e5659c5b79bd7a6664daa56603df080c6f9b
URL="https://raw.githubusercontent.com/gerryjackson/forth2012-test-suite/$COMMIT/src"
# runtests.fth's order, up to the word sets the prototype has
FILES="prelimtest.fth tester.fr core.fr coreplustest.fth utilities.fth errorreport.fth coreexttest.fth
doubletest.fth exceptiontest.fth facilitytest.fth filetest.fth toolstest.fth stringtest.fth"
# on the card too, for filetest's REQUIRED tests
HELPERS="required-helper1.fth required-helper2.fth"

dl="$root/tmp/forth-suite/$COMMIT"
mkdir -p "$dl"
for f in $FILES $HELPERS; do
    if [ ! -s "$dl/$f" ]; then
        echo "downloading $f"
        curl -sfL -o "$dl/$f.part" "$URL/$f"
        mv "$dl/$f.part" "$dl/$f"
    fi
done

work="$BUILD/suite"
rm -rf "$work"
mkdir -p "$work/card"
cp "$BUILD/FORTH.PRG" "$BUILD/FORTH.BNK" "$work/card/"
for f in $HELPERS; do
    cp "$dl/$f" "$work/card/"
done
for f in $FILES; do
    cp "$dl/$f" "$work/card/"
    echo "S\" $f\" INCLUDED"
    # core.fr's ACCEPT test waits for a line typed in: the test build's
    # ACCEPT reads TEST.IN's next line, so give it one there
    if [ "$f" = core.fr ]; then
        echo "This line was typed for ACCEPT"
    fi
done > "$work/suite.fs"
echo "REPORT-ERRORS" >> "$work/suite.fs"
: > "$work/suite.expected" # empty: every line printed shows as a difference

# emutest.sh fails (the output differs from the empty file); its diff is
# the output, one "+" line each
EMU_TIMEOUT=600 "$root/x16-kit/emutest/emutest.sh" "$work/card" "$work/card/FORTH.PRG" \
    "$work/suite.fs" > "$work/emutest.log" 2>&1 || true
sed -n 's/^      +//p' "$work/emutest.log" | tail -n +2 > "$BUILD/suite.out"
if [ ! -s "$BUILD/suite.out" ]; then
    echo "no output: see $work/emutest.log"
    tail -20 "$work/emutest.log"
    exit 1
fi
# the report: from errorreport.fth's table to the end
awk '/Error Report/ {p=1} p' "$BUILD/suite.out"
echo "(all output: $BUILD/suite.out)"
