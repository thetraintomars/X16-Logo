#!/usr/bin/env bash
# emu_bench.sh <dir-with-test-build> [bench.lg ...]
# Runs each benchmark (default tests/bench/*.lg) at real X16 speed and
# reports the time from @@BEGIN@@ to @@RAN@@, i.e. excluding boot,
# loading and the test build's screen checksum. The work is done by
# x16-kit/emutest/emubench.sh.
set -u
DIR="$1"
shift
[ $# -eq 0 ] && set -- tests/bench/*.lg
here=$(cd "$(dirname "$0")" && pwd)
EMU_INPUT=TEST.LG exec "$here/../x16-kit/emutest/emubench.sh" "$DIR" "$DIR/LOGO.PRG" "$@"
