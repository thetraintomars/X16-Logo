#!/usr/bin/env bash
# emu_logo_prepare.sh TEST CARD (or --done CARD)
# emutest.sh's EMU_PREPARE for X16 Logo's tests (tools/emu_logo_test.sh).
# A test whose first line is "; env: ..." is host-only (tools/run_tests.sh
# sets those variables), unless it only names a LOGO.CFG (LOGO_CFG=,
# relative to tests/): that file goes onto the card as LOGO.CFG.
set -u
t="$1"
card="$2"
rm -f "$card/LOGO.CFG"   # the last test's, if it had one
[ "$t" = --done ] && exit 0
head -1 "$t" | grep -q '^; env: ' || exit 0
envs=$(sed -n '1s/^; env: //p' "$t")
others=$(tr ' ' '\n' <<<"$envs" | grep -v -e '^LOGO_CFG=' -e '^$')
if [ -n "$others" ]; then
    echo "host only"
    exit 3
fi
cfg=$(tr ' ' '\n' <<<"$envs" | sed -n 's/^LOGO_CFG=//p')
[ -n "$cfg" ] && cp "tests/$cfg" "$card/LOGO.CFG"
exit 0
