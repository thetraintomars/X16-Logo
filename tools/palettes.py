#!/usr/bin/env python3
"""palettes.py: X16 Logo's 16-colour palettes to and from palette files.

  python3 tools/palettes.py export [-o DIR] [--format pal|gpl|both]
                                   [--full] [FILE.lg]
      Every NAME.palette procedure in FILE.lg (utils/retropalettes.lg by
      default) as DIR/NAME.pal (JASC-PAL) and/or DIR/NAME.gpl (GIMP),
      which Pixelorama, Aseprite and GIMP import. DIR is build/palettes
      by default. The colours are written as the X16 shows them: each of
      red, green and blue one of its 16 levels (0 17 34 ... 255). With
      --full, each file has all 256 colours: the palette's 16, then the
      X16's own 16-255 (VERA's defaults, src/hal/host/hal_host.c), so
      the whole palette can be designed and cycled in the drawing
      program and read back with PALETTE.READ.

  python3 tools/palettes.py import FILE.pal|FILE.gpl [--name NAME]
      A NAME.palette procedure (NAME from the file's name by default)
      for utils/retropalettes.lg, printed: the file's colours, up to 256,
      as it gives them (PALETTE.LOAD sets colour 0, 1, 2 ... in order and
      rounds each to the X16's levels; colours past the file's last stay
      as they are).

utils/palettefile.lg does the same on the X16: PALETTE.SAVE, PALETTE.READ.
"""
import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_LG = os.path.join(ROOT, 'utils', 'retropalettes.lg')

PROC = re.compile(r'^to ([\w.]+)\.palette\s*$(.*?)^end\s*$', re.M | re.S)
RGB = re.compile(r'\[(\d+) (\d+) (\d+)\]')


def shown(v):
    """the X16's level nearest v (0-255), as 0-255: what PALETTE.LOAD
    does (the nearest sixteenth, then percent, which comes back exact)"""
    return round(v / 17) * 17


def x16_defaults():
    """VERA's 256 power-on colours as (r, g, b) 0-255, from the host
    build's copy of them"""
    src = open(os.path.join(ROOT, 'src', 'hal', 'host', 'hal_host.c')).read()
    table = src[src.index('hal_host_pal[256] = {'):]
    table = table[:table.index('};')]
    vals = re.findall(r'0x([0-9A-Fa-f]{3})', table)
    assert len(vals) == 256, 'hal_host_pal: %d colours' % len(vals)
    return [tuple(int(h, 16) * 17 for h in v) for v in vals]


def palettes(path):
    """[(name, [(r, g, b) * 16])] from the file's NAME.palette procedures"""
    text = open(path, encoding='utf-8').read()
    out = []
    for m in PROC.finditer(text):
        cols = [tuple(int(x) for x in c) for c in RGB.findall(m.group(2))]
        if len(cols) == 16:
            out.append((m.group(1), cols))
    return out


def write_pal(path, cols):
    with open(path, 'w', newline='\r\n') as f:   # JASC files are CRLF
        f.write('JASC-PAL\n0100\n%d\n' % len(cols))
        for c in cols:
            f.write('%d %d %d\n' % c)


def write_gpl(path, name, cols):
    with open(path, 'w') as f:
        f.write('GIMP Palette\nName: %s\nColumns: %d\n#\n' % (name, min(len(cols), 16)))
        for i, c in enumerate(cols):
            f.write('%3d %3d %3d\tColour %d\n' % (c + (i,)))


def read_colours(path):
    """the colours of a .pal or .gpl file: every line that starts with
    three numbers 0-255 (the headers don't)"""
    cols = []
    for line in open(path, encoding='utf-8', errors='replace'):
        parts = line.split()
        if len(parts) >= 3 and all(p.isdigit() and int(p) <= 255 for p in parts[:3]):
            cols.append(tuple(int(p) for p in parts[:3]))
    return cols


def logo_proc(name, cols, source):
    """a NAME.palette procedure, laid out as F7 lays it out
    (tools/logofmt.py): lines inside the open bracket indented 4"""
    items = ['[%d %d %d]' % c for c in cols]
    lines, cur = [], '  palette.load ['
    for k, it in enumerate(items):
        add = it + (' ' if k < len(items) - 1 else ']')
        if len(cur) + len(add) > 70:
            lines.append(cur.rstrip() + ' ~')
            cur = '    '
        cur += add
    lines.append(cur)
    return '; from %s\nto %s.palette\n%s\nend\n' % (source, name, '\n'.join(lines))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    ex = sub.add_parser('export', help='palettes to .pal/.gpl files')
    ex.add_argument('lg', nargs='?', default=DEFAULT_LG)
    ex.add_argument('-o', '--dir', default=os.path.join(ROOT, 'build', 'palettes'))
    ex.add_argument('--format', choices=['pal', 'gpl', 'both'], default='both')
    ex.add_argument('--full', action='store_true',
                    help="all 256 colours: the X16's own 16-255 after the palette")
    im = sub.add_parser('import', help='a .pal/.gpl file as a Logo procedure')
    im.add_argument('file')
    im.add_argument('--name')
    a = ap.parse_args()

    if a.cmd == 'export':
        pals = palettes(a.lg)
        if not pals:
            sys.exit('palettes.py: no NAME.palette procedures in %s' % a.lg)
        os.makedirs(a.dir, exist_ok=True)
        rest = x16_defaults()[16:] if a.full else []
        for name, cols in pals:
            cols = [tuple(shown(v) for v in c) for c in cols] + rest
            if a.format in ('pal', 'both'):
                write_pal(os.path.join(a.dir, name + '.pal'), cols)
            if a.format in ('gpl', 'both'):
                write_gpl(os.path.join(a.dir, name + '.gpl'), name, cols)
        print('palettes.py: %d palettes to %s' % (len(pals), a.dir))
    else:
        cols = read_colours(a.file)
        if not cols:
            sys.exit('palettes.py: no colours in %s' % a.file)
        if len(cols) > 256:
            print('palettes.py: %d colours; the X16 has 256, so the first 256'
                  % len(cols), file=sys.stderr)
            cols = cols[:256]
        name = a.name or re.sub(r'[^\w.]', '', os.path.splitext(os.path.basename(a.file))[0]).lower()
        sys.stdout.write(logo_proc(name, cols, os.path.basename(a.file)))


if __name__ == '__main__':
    main()
