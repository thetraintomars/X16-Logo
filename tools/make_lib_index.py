#!/usr/bin/env python3
"""make_lib_index.py LOGOLIB_DIR > LOGOLIB_DIR/INDEX.TXT

The library's index, so LIBRARY (LOGOLIB/LIBRARY.LG) can list the
procedures without loading them: for each NAME.LG, two lines, the name
(lower case) and the file's first comment line (its usage, for a later
HELP). Sorted by name; BACKQUOTE.LG is listed as `, its procedure.
Helpers (LIB.*) are left out. The Makefile runs
this whenever a library file changes; the result is committed, as the
host build reads lib/ directly."""
import os
import sys

d = sys.argv[1]
out = []
for f in sorted(os.listdir(d)):
    if not f.endswith('.LG') or f.startswith('LIB.'):
        continue
    first = ''
    with open(os.path.join(d, f), encoding='latin-1') as fh:
        for line in fh:
            if line.startswith(';'):
                first = line[1:].strip()
                break
    name = f[:-3].lower()
    if name == 'backquote':   # its procedure is ` (autoload maps it, repl.c)
        name = '`'
    out.append((name, first))
for name, text in sorted(out):
    sys.stdout.write(name + '\n' + text + '\n')
