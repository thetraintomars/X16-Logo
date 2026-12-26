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
[ $# -eq 0 ] && set -- examples/*.lg examples/*/*.lg demos/*.lg utils/*.lg tests/*.lg lib/LOGOLIB/*.LG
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
exit $fail
