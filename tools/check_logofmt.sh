#!/usr/bin/env bash
# check_logofmt.sh <host-binary> [file...]
# Checks that tools/logofmt.py formats like the editor's F7
# (lib/LOGOLIB/EDIT.F7.LG), and the VS Code extension's copy
# (editors/vscode/logofmt.js) like logofmt.py, when node is installed: each file is formatted by both, and the
# results must be the same byte for byte. The host build is given each
# line built from its character codes, so no reader changes it (the
# editor hands F7 the raw text too). With no files, checks every .lg
# file in examples/ and tests/ and every LOGOLIB .LG file.
set -u
BIN="$1"; shift
shopt -s nullglob
[ $# -eq 0 ] && set -- examples/*.lg examples/*/*.lg demos/*.lg demos/*/*.lg utils/*.lg tests/*.lg tests/cart/*.lg tests/logoforth/*.lg lib/LOGOLIB/*.LG
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"; rm -f lib/fmtcheck.tmp' EXIT
fail=0; n=0
command -v node >/dev/null && NODE_OK=1
for f in "$@"; do
    # F7 refuses a line past 255 characters ("Line n is too long for this
    # key"), so such a file can't be compared (tests/edit.lg tests that)
    if awk 'length > 255 { found = 1 } END { exit !found }' "$f"; then
        echo "skip  $f (a line past 255 characters: F7 won't format it)"
        continue
    fi
    n=$((n + 1))
    python3 - "$f" > "$tmp/drive.lg" <<'EOF'
import sys
lines = open(sys.argv[1], encoding='latin-1', newline='').read().split('\n')
if lines and lines[-1] == '':
    lines.pop()
print('to codes :l')
print('output ifelse emptyp :l ["||] [word char first :l codes bf :l]')
print('end')
print('make "lines []')
for l in lines:
    # in pieces: the reader takes lines of up to 255 characters
    print('make "w "||')
    for k in range(0, len(l), 40):
        print('make "w word :w codes [%s]' % ' '.join(str(ord(c)) for c in l[k:k + 40]))
    print('make "lines lput :w :lines')
print('openwrite "fmtcheck.tmp setwrite "fmtcheck.tmp')
print('foreach edit.f7 :lines 1 [type ? type char 10]')
print('setwrite [] close "fmtcheck.tmp')
print('bye')
EOF
    "$BIN" < "$tmp/drive.lg" >/dev/null 2>&1
    python3 tools/logofmt.py --stdout "$f" > "$tmp/py"
    if ! cmp -s lib/fmtcheck.tmp "$tmp/py"; then
        echo "DIFFERS: $f"; diff lib/fmtcheck.tmp "$tmp/py" | head -6
        fail=1
    fi
    if command -v node >/dev/null &&
       ! node editors/vscode/logofmt.js "$f" | cmp -s - "$tmp/py"; then
        echo "DIFFERS (logofmt.js): $f"
        node editors/vscode/logofmt.js "$f" | diff - "$tmp/py" | head -6
        fail=1
    fi
    rm -f lib/fmtcheck.tmp
done
[ $fail = 0 ] && echo "logofmt: $n files format the same as F7${NODE_OK:+ (and logofmt.js)}"

# Lines past 255, which F7 refuses, are split by the PC formatters
# (2026-12-27): tests/fmtwrap/long.in must give long.out in both, with
# the same warnings, and F7 must leave long.out's lines of 255 or less
# as they are (the long one is there for its warning).
if [ "${CHECK_WRAP:-1}" = 1 ]; then
    w=tests/fmtwrap
    python3 tools/logofmt.py --stdout $w/long.in > "$tmp/wpy" 2> "$tmp/wpyw"
    if ! cmp -s "$tmp/wpy" $w/long.out; then
        echo "DIFFERS: $w/long.in split by logofmt.py"; diff $w/long.out "$tmp/wpy" | head -6; fail=1
    fi
    if command -v node >/dev/null; then
        node editors/vscode/logofmt.js $w/long.in > "$tmp/wjs" 2> "$tmp/wjsw"
        if ! cmp -s "$tmp/wjs" $w/long.out || ! cmp -s "$tmp/wjsw" "$tmp/wpyw"; then
            echo "DIFFERS: $w/long.in split by logofmt.js"; fail=1
        fi
    fi
    grep -q 'no space to split at' "$tmp/wpyw" || { echo "no warning for $w/long.in"; fail=1; }
    awk 'length <= 255' $w/long.out > "$tmp/wrapped.lg"
    # F7 gives what logofmt.py does (the check above), and that is the file
    python3 tools/logofmt.py --check "$tmp/wrapped.lg" > /dev/null ||
        { echo "logofmt.py changes $w/long.out's split lines"; fail=1; }
    CHECK_WRAP=0 "$0" "$BIN" "$tmp/wrapped.lg" > "$tmp/wf7" || { cat "$tmp/wf7"; fail=1; }
    [ $fail = 0 ] && echo "logofmt: lines past 255 split alike, and F7 keeps them"
fi
exit $fail
