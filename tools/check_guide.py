#!/usr/bin/env python3
"""check_guide.py [--write]

Checks the beginner's guide (docs/guide/NN-*.md) against the host build
(build/host/logo): every ```logo block of a chapter is run, in order, in
one Logo session, and any error fails the check. A block fenced as
```logo norun is shown but not run (one that waits for keys, or that
shows a mistake on purpose).

A line <!-- picture: NAME --> after a block names a picture of the
screen at that point: the chapter's blocks up to there, run in a fresh
session, saved as docs/guide/img/NAME.png (twice size, pixels kept
sharp, every turtle hidden). Each chapter's procedures (the blocks that start with TO) are
collected into examples/guide/NN-name.lg, so they can be LOADed.

Without --write it only checks that the pictures and example files are
up to date; with --write it makes them."""
import glob, os, re, struct, subprocess, sys, tempfile, zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOGO = os.path.join(ROOT, 'build', 'host', 'logo')
GUIDE = os.path.join(ROOT, 'docs', 'guide')
IMG = os.path.join(GUIDE, 'img')
EXAMPLES = os.path.join(ROOT, 'examples', 'guide')

# an error anywhere: show the marker, then back to the prompt
HEADER = 'make "erract [print "@@error throw "toplevel]\n'
FENCE = re.compile(r'^```(\S*)\s*(.*)$')
PICTURE = re.compile(r'^<!--\s*picture:\s*([\w-]+)\s*-->\s*$')


def parse(path):
    """the chapter's blocks: [(text, options, [picture names])]"""
    blocks, cur, lang, opts = [], None, None, ''
    for line in open(path, encoding='utf-8'):
        line = line.rstrip('\n')
        m = FENCE.match(line)
        if cur is None and m and m.group(1):
            cur, lang, opts = [], m.group(1), m.group(2)
            continue
        if cur is not None and line.startswith('```'):
            if lang == 'logo':
                blocks.append(['\n'.join(cur) + '\n', opts.split(), []])
            cur = None
            continue
        if cur is not None:
            cur.append(line)
            continue
        p = PICTURE.match(line)
        if p:
            if not blocks:
                sys.exit(f'{path}: picture {p.group(1)} before any logo block')
            blocks[-1][2].append(p.group(1))
    return blocks


def run(text, screen=None):
    env = dict(os.environ)
    if screen:
        env['LOGO_SCREEN'] = screen
    r = subprocess.run([LOGO], input=(HEADER + text).encode('latin-1'),
                       capture_output=True, env=env, cwd=ROOT, timeout=600)
    return r.stdout.decode('latin-1') + r.stderr.decode('latin-1')


def png(ppm_path):
    """a PPM (P6) as PNG bytes, each pixel 2x2"""
    data = open(ppm_path, 'rb').read()
    magic, w, h, mx, px = data.split(maxsplit=4)
    w, h = int(w), int(h)
    rows = []
    for y in range(h):
        row = px[y * w * 3:(y + 1) * w * 3]
        wide = b''.join(row[i:i + 3] * 2 for i in range(0, len(row), 3))
        rows += [b'\0' + wide] * 2

    def chunk(kind, body):
        c = struct.pack('>I', len(body)) + kind + body
        return c + struct.pack('>I', zlib.crc32(kind + body))
    return (b'\x89PNG\r\n\x1a\n'
            + chunk(b'IHDR', struct.pack('>IIBBBBB', w * 2, h * 2, 8, 2, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(b''.join(rows), 9))
            + chunk(b'IEND', b''))


def update(path, content, write, stale):
    old = open(path, 'rb').read() if os.path.exists(path) else None
    if old == content:
        return
    if write:
        open(path, 'wb').write(content)
    else:
        stale.append(os.path.relpath(path, ROOT))


def main():
    write = '--write' in sys.argv[1:]
    os.makedirs(IMG, exist_ok=True)
    os.makedirs(EXAMPLES, exist_ok=True)
    failed, stale = False, []
    for path in sorted(glob.glob(os.path.join(GUIDE, '[0-9][0-9]-*.md'))):
        name = os.path.basename(path)[:-3]
        blocks = parse(path)
        runnable = [b for b in blocks if 'norun' not in b[1]]
        out = run(''.join(b[0] for b in runnable))
        if '@@error' in out:
            failed = True
            print(f'FAIL  {name}')
            lines = out.splitlines()
            for i, l in enumerate(lines):
                if '@@error' in l:
                    print('      ' + '\n      '.join(lines[max(0, i - 3):i]))
        else:
            print(f'ok    {name}')
        for i, b in enumerate(runnable):
            for pic in b[2]:
                with tempfile.TemporaryDirectory() as d:
                    ppm = os.path.join(d, 'screen.ppm')
                    run(''.join(x[0] for x in runnable[:i + 1])
                        + 'clearwhens tell iseq 1 32 ht\n', ppm)
                    update(os.path.join(IMG, pic + '.png'), png(ppm), write, stale)
        procs = [b[0] for b in blocks
                 if b[0].lstrip().lower().startswith('to ') and 'norun' not in b[1]]
        if procs:
            text = (f'; The procedures from the guide\'s chapter {name}\n'
                    f'; (docs/guide/{name}.md; made by tools/check_guide.py)\n\n'
                    + '\n'.join(procs))
            update(os.path.join(EXAMPLES, name + '.lg'), text.encode('latin-1'),
                   write, stale)
    for s in stale:
        print(f'stale {s} (tools/check_guide.py --write)')
    sys.exit(1 if failed or stale else 0)


if __name__ == '__main__':
    main()
