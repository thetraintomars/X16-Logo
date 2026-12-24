#!/usr/bin/env python3
"""check_guide.py [--write]

Checks the beginner's guide (docs/guide/NN-*.md), and the reference
(docs/reference/NN-*.md, each file its own session, its examples as the
guide's), against the host build
(build/host/logo): every ```logo block of a chapter is run, in order, in
one Logo session, and any error fails the check. A block fenced as
```logo norun is shown but not run (one that waits for keys). A block
fenced as ```logo error shows a mistake on purpose: it must stop with an
error, and the error is part of its output. The checker sets ERRACT to
its own list before every block, so a block may change ERRACT for
itself.

A ```text block straight after a ```logo block (only blank lines
between) is what that block prints: the checker compares Logo's real
output with it, line by line (trailing spaces and blank lines ignored).

Lines <!-- input: words --> after a block are typed after the block's
last line, for programs that read the keyboard (READLIST, READWORD): put
the instruction that reads them last in the block. The X16 shows what
is typed and the host doesn't, so a ```text block may show the typed
lines among the output, alone or after a PAUSE prompt ("fact? show :n"):
they're taken out, in order, before comparing.

A line <!-- picture: NAME --> after a block names a picture of the
screen at that point: the chapter's blocks up to there, run in a fresh
session, saved as docs/guide/img/NAME.png (640x480: a 320x240 screen
twice size, pixels kept sharp), every turtle hidden;
<!-- picture: NAME turtles --> leaves the turtles as they are (their
sprites drawn as the X16 shows them, in 320x240 only). Each chapter's procedures (the blocks that start with TO) are
collected into examples/guide/NN-name.lg, so they can be LOADed.

Without --write it only checks that the pictures and example files are
up to date; with --write it makes them."""
import glob, os, re, struct, subprocess, sys, tempfile, zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOGO = os.path.join(ROOT, 'build', 'host', 'logo')
GUIDE = os.path.join(ROOT, 'docs', 'guide')
REFERENCE = os.path.join(ROOT, 'docs', 'reference')
IMG = os.path.join(GUIDE, 'img')
EXAMPLES = os.path.join(ROOT, 'examples', 'guide')

# an error anywhere: show the marker, then back to the prompt
HEADER = 'make "erract [print "@@error throw "toplevel]\n'
FENCE = re.compile(r'^```(\S*)\s*(.*)$')
PICTURE = re.compile(r'^<!--\s*picture:\s*([\w-]+)(\s+turtles)?\s*-->\s*$')
INPUT = re.compile(r'^<!--\s*input:\s?(.*?)\s*-->\s*$')


class Block:
    def __init__(self, text, opts):
        self.text, self.opts = text, opts
        self.pics, self.input, self.expect = [], [], None
        self.run = 'norun' not in opts
        self.error = 'error' in opts

    def session(self):
        return self.text + ''.join(l + '\n' for l in self.input)


def parse(path):
    """the chapter's ```logo blocks, with their pictures, typed input and
    expected output"""
    blocks, cur, lang, opts = [], None, None, ''
    adjacent = False   # only blank lines since the last logo block ended
    for line in open(path, encoding='utf-8'):
        line = line.rstrip('\n')
        m = FENCE.match(line)
        if cur is None and m and m.group(1):
            cur, lang, opts = [], m.group(1), m.group(2)
            continue
        if cur is not None and line.startswith('```'):
            text = '\n'.join(cur) + '\n'
            if lang == 'logo':
                blocks.append(Block(text, opts.split()))
            elif lang == 'text' and adjacent and blocks[-1].run:
                blocks[-1].expect = text
            adjacent = lang == 'logo'
            cur = None
            continue
        if cur is not None:
            cur.append(line)
            continue
        p, i = PICTURE.match(line), INPUT.match(line)
        if (p or i) and not blocks:
            sys.exit(f'{path}: a picture or input before any logo block')
        if p:
            blocks[-1].pics.append((p.group(1), bool(p.group(2))))
        elif i:
            blocks[-1].input.append(i.group(1))
        elif line.strip():
            adjacent = False
    return blocks


def lines(text):
    out = [l.rstrip() for l in text.split('\n')]
    while out and not out[-1]:
        out.pop()
    while out and not out[0]:
        out.pop(0)
    return out


def run(text, screen=None):
    """run a session; files it writes go to a fresh folder (LOGO_FSROOT),
    with the library linked in, so the guide leaves nothing behind"""
    env = dict(os.environ)
    if screen:
        env['LOGO_SCREEN'] = screen
    with tempfile.TemporaryDirectory() as fs:
        os.symlink(os.path.join(ROOT, 'lib', 'LOGOLIB'), os.path.join(fs, 'LOGOLIB'))
        env['LOGO_FSROOT'] = fs
        r = subprocess.run([LOGO], input=(HEADER + text).encode('latin-1'),
                           capture_output=True, env=env, cwd=ROOT, timeout=600)
    return r.stdout.decode('latin-1') + r.stderr.decode('latin-1')


def png(ppm_path):
    """a PPM (P6) as PNG bytes: a 320x240 screen with each pixel 2x2, a
    640x480 one as it is (both come out 640x480)"""
    data = open(ppm_path, 'rb').read()
    magic, w, h, mx, px = data.split(maxsplit=4)
    w, h = int(w), int(h)
    k = 1 if w >= 640 else 2
    rows = []
    for y in range(h):
        row = px[y * w * 3:(y + 1) * w * 3]
        wide = b''.join(row[i:i + 3] * k for i in range(0, len(row), 3))
        rows += [b'\0' + wide] * k

    def chunk(kind, body):
        c = struct.pack('>I', len(body)) + kind + body
        return c + struct.pack('>I', zlib.crc32(kind + body))
    return (b'\x89PNG\r\n\x1a\n'
            + chunk(b'IHDR', struct.pack('>IIBBBBB', w * k, h * k, 8, 2, 0, 0, 0))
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
    paths = (sorted(glob.glob(os.path.join(GUIDE, '[0-9][0-9]-*.md')))
             + sorted(glob.glob(os.path.join(REFERENCE, '[0-9][0-9]-*.md'))))
    for path in paths:
        ref = os.path.dirname(path) == REFERENCE
        name = ('reference/' if ref else '') + os.path.basename(path)[:-3]
        blocks = parse(path)
        runnable = [b for b in blocks if b.run]
        out = run(''.join(HEADER + f'print "@@block.{i}\n' + b.session()
                          for i, b in enumerate(runnable)))
        problems = []
        parts = re.split(r'^@@block\.(\d+)\n', out, flags=re.M)
        got = {int(parts[k]): parts[k + 1] for k in range(1, len(parts) - 1, 2)}
        for i, b in enumerate(runnable):
            seg = got.get(i, '')
            if b.error:
                if '@@error' not in seg:
                    problems.append('no error from\n      ' + '\n      '.join(lines(b.text)))
                got[i] = '\n'.join(l for l in seg.split('\n') if l != '@@error')
            elif '@@error' in seg:
                ls = seg.splitlines()
                for k, l in enumerate(ls):
                    if '@@error' in l:
                        problems.append('error:\n      ' + '\n      '.join(ls[max(0, k - 3):k]))
        for i, b in enumerate(runnable):
            if b.expect is None:
                continue
            want, typed = lines(b.expect), list(b.input)
            if typed:   # the typed lines, shown on the X16, not echoed here
                kept = []
                for l in want:
                    if typed and (l == typed[0].rstrip()
                                  or l.endswith('? ' + typed[0].rstrip())):
                        typed.pop(0)
                    else:
                        kept.append(l)
                want = kept
            if lines(got.get(i, '')) != want:
                problems.append('output of\n      ' + '\n      '.join(lines(b.text))
                                + '\n    was\n      ' + '\n      '.join(lines(got.get(i, '')))
                                + '\n    the guide says\n      ' + '\n      '.join(lines(b.expect)))
        if problems:
            failed = True
            print(f'FAIL  {name}')
            for pr in problems:
                print('    ' + pr)
        else:
            print(f'ok    {name}')
        for i, b in enumerate(runnable):
            for pic, turtles in b.pics:
                with tempfile.TemporaryDirectory() as d:
                    ppm = os.path.join(d, 'screen.ppm')
                    run(''.join(x.session() for x in runnable[:i + 1])
                        + ('clearwhens\n' if turtles else 'clearwhens tell iseq 1 32 ht\n'), ppm)
                    update(os.path.join(IMG, pic + '.png'), png(ppm), write, stale)
        procs = [b.text for b in blocks
                 if b.text.lstrip().lower().startswith('to ') and b.run]
        if procs and not ref:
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
