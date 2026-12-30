#!/usr/bin/env bash
# emu_profile.sh PROG_A.lg PROG_B.lg [N]
# Instruction-level profile of the X16 build: per-function and
# per-source-line instruction counts of B minus A, divided by N (A =
# "loop 0", B = "loop 50", N = 50 gives the cost of one iteration). Uses
# the LOGO_TEST_FILE build in build/x16test (`make emu-logo-test`
# first); for per-line results build it with -g:
#   make X16_DIR=build/x16test X16_EXTRA="-DLOGO_TEST_FILE -g" build/x16test/LOGO.PRG
# The work is done by x16-kit/emutest/emuprofile.sh (settings TOP,
# ADDRS, OBJDUMP: see there). PROF_DIR=dir profiles another test build
# (build/x16forthtest: Logo with Forth inside).
set -eu
DIR=${PROF_DIR:-build/x16test}
here=$(cd "$(dirname "$0")" && pwd)
# the card: LOGO.BNK and the library. Without the library a program
# using ISEQ, PICK ... stops at once with "I don't know how to", and
# B - A comes out near 0.
W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT
cp "$DIR/LOGO.BNK" "$W/"
cp -R "$DIR/LOGOLIB" "$W/"
EMU_INPUT=TEST.LG "$here/../x16-kit/emutest/emuprofile.sh" "$DIR/LOGO.elf" "$W" "$DIR/LOGO.PRG" \
    "$1" "$2" "${3:-1}"
