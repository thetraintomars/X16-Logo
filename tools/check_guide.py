#!/usr/bin/env python3
"""check_guide.py [--write] [NN ...]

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
collected into examples/guide/NN-name.lg, so they can be LOADed (and a
Forth chapter's files, below, go there by their names).

A chapter with the line <!-- build: forth --> (before its first block)
needs Logo with Forth inside (make LOGO_FORTH=1), which the host build
can't be: Forth's core is 65C02 code. Its blocks run instead in x16emu,
on the LOGO_FORTH=1 test build (build/x16forthtest, made here if it is
out of date), in one session from TEST.LG; a ```forth file=NAME block
is shown as Forth and put on that SD card as NAME (for FORTHLOAD), and
its pictures are the emulator's whole screen (x16-kit/emutest's
emushot.sh), in FULLSCREEN, so without the text. Without x16emu
(X16EMU, else x16emu on the PATH) such a chapter is skipped, and says
so.

Without --write it only checks that the pictures and example files are
up to date; with --write it makes them. Chapter numbers (42 55) check
only those guide chapters, refNN (ref16) only that reference file."""
import glob, os, re, shutil, struct, subprocess, sys, tempfile, time, zlib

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
BUILD = re.compile(r'^<!--\s*build:\s*(\w+)\s*-->\s*$')
FORTH_DIR = os.path.join(ROOT, 'build', 'x16forthtest')
# a name or a path, found on the PATH or checked to be there: the
# Makefile passes its default (x16emu) even where there is none, as on
# GitHub's CI, which must skip the emulator's chapters, not fail
X16EMU = shutil.which(os.environ.get('X16EMU') or 'x16emu')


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
    expected output; its build (None: the host's) and Forth files"""
    blocks, cur, lang, opts = [], None, None, ''
    adjacent = False   # only blank lines since the last logo block ended
    build, files = None, {}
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
            elif lang == 'forth':
                for o in opts.split():
                    if o.startswith('file='):
                        files[o[5:]] = text
            adjacent = lang == 'logo'
            cur = None
            continue
        if cur is not None:
            cur.append(line)
            continue
        bm = BUILD.match(line)
        if bm:
            if blocks:
                sys.exit(f'{path}: the build line comes before any logo block')
            build = bm.group(1)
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
    if build not in (None, 'forth'):
        sys.exit(f'{path}: no build called {build}')
    return blocks, build, files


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


def forth_build():
    """build/x16forthtest up to date (make decides)"""
    r = subprocess.run(['make', '--no-print-directory', 'LOGO_FORTH=1',
                        'X16_DIR=build/x16forthtest', 'X16_EXTRA=-DLOGO_TEST_FILE',
                        'build/x16forthtest/LOGO.PRG'], cwd=ROOT,
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit('check_guide: the LOGO_FORTH=1 test build failed:\n' + r.stdout[-2000:]
                 + r.stderr[-2000:])


def forth_card(d, files):
    """an SD card for the Forth build in folder d: Logo, its banks, the
    library with Logo with Forth's own files (lib/FORTHLIB, and
    FORTHHELP's help files: the Makefile's FORTH_LIB_FILES), the
    chapter's Forth files"""
    for f in ('LOGO.PRG', 'LOGO.BNK'):
        shutil.copy(os.path.join(FORTH_DIR, f), d)
    shutil.copytree(os.path.join(ROOT, 'lib', 'LOGOLIB'), os.path.join(d, 'LOGOLIB'))
    for f in (sorted(glob.glob(os.path.join(ROOT, 'lib', 'FORTHLIB', '*.LG')))
              + ['forth/help/FHELP.TXT', 'forth/help/FHELP.IDX']):
        shutil.copy(os.path.join(ROOT, f), os.path.join(d, 'LOGOLIB'))
    for name, text in files.items():
        open(os.path.join(d, name), 'w', encoding='latin-1').write(text)


SUMS = re.compile(r'^(screen|sound) [0-9a-f]{8}$')


def run_emu(text, files):
    """run a session in x16emu on the Forth build (TEST.LG): what it
    printed between @@BEGIN@@ and @@END@@, as emutest.sh takes it,
    without the test build's screen and sound sums"""
    with tempfile.TemporaryDirectory() as d:
        forth_card(d, files)
        open(os.path.join(d, 'TEST.LG'), 'wb').write((HEADER + text).encode('latin-1'))
        log = os.path.join(d, 'emu.log')
        with open(log, 'wb') as lf:
            p = subprocess.Popen([X16EMU, '-sound', 'none', '-fsroot', d,
                                  '-prg', os.path.join(d, 'LOGO.PRG'), '-run',
                                  '-echo', 'iso', '-warp', '-ram', '2048'],
                                 stdout=lf, stderr=subprocess.STDOUT)
            end = time.time() + 600
            while time.time() < end and p.poll() is None:
                if b'@@END@@' in open(log, 'rb').read():
                    break
                time.sleep(0.25)
            p.kill()
            p.wait()
        out = open(log, 'rb').read().decode('latin-1').replace('\r', '\n')
    if '@@END@@' not in out:
        return '@@error (no @@END@@ from x16emu)\n'
    got = out.split('@@BEGIN@@', 1)[-1].split('@@END@@', 1)[0].split('\n')[1:]
    return '\n'.join(l for l in got
                     if not (l.startswith('@@') and l.endswith('@@')) and not SUMS.match(l))


def shot_emu(text, files, out_png):
    """the emulator's screen at the end of a session, as a PNG"""
    with tempfile.TemporaryDirectory() as d:
        card = os.path.join(d, 'card')
        os.mkdir(card)
        forth_card(card, files)
        test = os.path.join(d, 'shot.lg')
        # FULLSCREEN at the end: the picture without the text, where the
        # test build's markers (@@RAN@@ ...) would show
        open(test, 'wb').write((HEADER + text + 'fullscreen\n').encode('latin-1'))
        env = dict(os.environ, X16EMU=X16EMU, EMU_INPUT='TEST.LG')
        subprocess.run([os.path.join(ROOT, 'x16-kit', 'emutest', 'emushot.sh'), card,
                        os.path.join(card, 'LOGO.PRG'), test, out_png],
                       env=env, cwd=ROOT, capture_output=True, check=True)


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
    forth_built = False
    paths = (sorted(glob.glob(os.path.join(GUIDE, '[0-9][0-9]-*.md')))
             + sorted(glob.glob(os.path.join(REFERENCE, '[0-9][0-9]-*.md'))))
    # chapter numbers given (42 55), or reference files (ref16): only
    # those, for a quicker check while writing
    only = [a for a in sys.argv[1:] if not a.startswith('--')]
    if only:
        paths = [p for p in paths
                 if (os.path.dirname(p) == GUIDE and os.path.basename(p)[:2] in only)
                 or (os.path.dirname(p) == REFERENCE and 'ref' + os.path.basename(p)[:2] in only)]
    for path in paths:
        ref = os.path.dirname(path) == REFERENCE
        name = ('reference/' if ref else '') + os.path.basename(path)[:-3]
        blocks, build, files = parse(path)
        runnable = [b for b in blocks if b.run]
        session = ''.join(HEADER + f'print "@@block.{i}\n' + b.session()
                          for i, b in enumerate(runnable))
        if build == 'forth':
            if not X16EMU:
                print(f'skip  {name} (Logo with Forth: needs x16emu)')
                continue
            if not forth_built:
                forth_build()
                forth_built = True
            out = run_emu(session, files)
        else:
            out = run(session)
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
                if build == 'forth':   # the emulator's screen, as it is
                    with tempfile.TemporaryDirectory() as d:
                        shot = os.path.join(d, 'shot.png')
                        shot_emu(''.join(x.session() for x in runnable[:i + 1])
                                 + ('clearwhens\n' if turtles else 'clearwhens tell iseq 1 32 ht\n'),
                                 files, shot)
                        update(os.path.join(IMG, pic + '.png'), open(shot, 'rb').read(),
                               write, stale)
                    continue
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
        for fname, ftext in (files.items() if not ref else ()):   # a Forth chapter's files, for FORTHLOAD
            update(os.path.join(EXAMPLES, fname), ftext.encode('latin-1'), write, stale)
    for s in stale:
        print(f'stale {s} (tools/check_guide.py --write)')
    sys.exit(1 if failed or stale else 0)


if __name__ == '__main__':
    main()
