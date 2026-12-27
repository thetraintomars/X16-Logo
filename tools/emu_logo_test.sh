#!/usr/bin/env bash
# emu_logo_test.sh <dir-with-test-build>
# Runs each tests/*.lg on the X16 emulator using the LOGO_TEST_FILE build
# (which reads TEST.LG instead of the keyboard and prints @@BEGIN@@ /
# @@END@@ around the session), and diffs the echoed output with the same
# .expected files the host build uses. The work is done by
# x16-kit/emutest/emutest.sh; this sets it up for Logo.
#
#   TESTS="tests/gc.lg"   run selected tests
#   EMU_RAM=512           machine size in KB (default 2048)
#   EMU_TIMEOUT=180       seconds per test
#   EMU_CART=x.crt        boot this cartridge instead of loading LOGO.PRG
#   EMU_FSROOT=dir        the emulated SD card (default: the build dir);
#                         with EMU_CART, a folder without LOGOLIB tests
#                         the cartridge's library
#
# A test also fails if its stacks got too deep (high-water marks printed
# by the test build): more than HW_MAX bytes of the 256-byte 6502 stack
# (the rest is for interrupts), or less than C_SPARE bytes of C stack
# left. Recursive C code is what overflows them (docs/NEXT.md).
set -u
DIR="$1"
here=$(cd "$(dirname "$0")" && pwd)
# word splitting on purpose: TESTS is a list of files
# shellcheck disable=SC2086
EMU_INPUT=TEST.LG EMU_PREPARE="$here/emu_logo_prepare.sh" \
    exec "$here/../x16-kit/emutest/emutest.sh" "${EMU_FSROOT:-$DIR}" "$DIR/LOGO.PRG" \
    ${TESTS:-tests/*.lg}
