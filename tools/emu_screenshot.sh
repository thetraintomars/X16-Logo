#!/usr/bin/env bash
# emu_screenshot.sh prog.lg out.png
# Runs a Logo program in x16emu (LOGO_TEST_FILE build in build/x16test;
# `make emu-logo-test` builds it) and saves the screen at the end of the
# run as a PNG (needs python3 with Pillow). The work is done by
# x16-kit/emutest/emushot.sh: normal speed, KEEP=file.gif keeps the GIF.
# SHOT_DIR=dir takes another test build (build/x16forthtest: Logo with
# Forth inside), whose Forth files (*.fs) go on the card too.
set -eu
DIR=${SHOT_DIR:-build/x16test}
here=$(cd "$(dirname "$0")" && pwd)
# the card: LOGO.BNK and the library, for programs that use it
W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT
cp "$DIR/LOGO.BNK" "$W/"
cp -R "$DIR/LOGOLIB" "$W/"
for f in "$DIR"/*.fs; do [ -e "$f" ] && cp "$f" "$W/"; done
EMU_INPUT=TEST.LG "$here/../x16-kit/emutest/emushot.sh" "$W" "$DIR/LOGO.PRG" "$1" "$2"
