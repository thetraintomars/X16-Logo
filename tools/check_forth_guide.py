#!/usr/bin/env python3
r"""check_forth_guide.py [--write] [NN ...] [ref | refNN ...]

Checks the Forth guide (docs/forth-guide/NN-*.md) against FORTH.PRG, in
x16emu: every ```forth block of a chapter is run, in order, in one Forth
session (FORTH.PRG's test build reading TEST.IN), and any error fails
the check. As in the Logo guide (tools/check_guide.py, whose rules these
follow):

  ```forth norun      shown, not run (one that waits for keys forever)
  ```forth error      a mistake on purpose: it must stop with an error,
                      and the message is part of its output
  ```forth file=NAME  shown, not run: put on the SD card as NAME, for
                      INCLUDE (and copied to examples/forth-guide/)
  ```text             straight after a run block (only blank lines
                      between): what it prints, compared line by line
                      (trailing spaces and blank lines ignored)
  <!-- input: words -->  after a block: a line typed after it (ACCEPT,
                      which in the test build reads the next line); its
                      ```text shows the screen, the typed words and their
                      new line included
  <!-- picture: NAME -->  the screen after the chapter's blocks up to
                      there, its text cleared, saved as
                      docs/forth-guide/img/NAME.png (x16-kit/emutest's
                      emushot.sh: the whole screen, 640x480)

FORTH.PRG's test build prints @@error@@ after an error's message
(fmain.c), which is how errors are found; and, as the session's first
line is "\ @@lines", it ends each line's output as the prompt does (the
"ok" and new line), so a ```text block shows a line's output on a line
of its own, as on the screen (without the "ok"s). Each chapter's definitions
(: ... ; and the lines making a VARIABLE, CONSTANT, VALUE or CREATE
table, with their comments, not the lines that try them out, nor
MARKERs) are collected into examples/forth-guide/NN-name.fs, for
INCLUDE; that file is included in a fresh Forth too, and must load
without an error.

The build (build/forthguide) is made with forth/build.sh when any of
its sources is newer. Needs x16emu (X16EMU, else on the PATH); without
it every chapter is skipped, and says so. Without --write it only
checks that the pictures and example files are up to date; with
--write it makes them. Chapter numbers (10 16) check only those.

The Forth reference (docs/forth-reference/NN-*.md) is checked the same
way, each file in a session of its own, with HELP's files
(forth/help/FHELP.TXT, FHELP.IDX: tools/make_help.py --forth) on the
card, and the stack emptied before each block, so a block's .S shows
only its own numbers; its words aren't collected into examples. "ref"
checks only the reference, "ref03" its file 03."""
import glob, os, re, shutil, subprocess, sys, tempfile, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check_guide import FENCE, PICTURE, INPUT, lines, update   # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GUIDE = os.path.join(ROOT, 'docs', 'forth-guide')
IMG = os.path.join(GUIDE, 'img')
EXAMPLES = os.path.join(ROOT, 'examples', 'forth-guide')
REFERENCE = os.path.join(ROOT, 'docs', 'forth-reference')
HELP_FILES = [os.path.join(ROOT, 'forth', 'help', f) for f in ('FHELP.TXT', 'FHELP.IDX')]
# (a reference session's first line: a word that empties the stack)
CLEAR = ': @@clear depth 0 ?do drop loop ;\n'

BUILD = os.path.join(ROOT, 'build', 'forthguide')
# a name or a path, found on the PATH or checked to be there: the
# Makefile passes its default (x16emu) even where there is none, as on
# GitHub's CI, which must skip the emulator's chapters, not fail
X16EMU = shutil.which(os.environ.get('X16EMU') or 'x16emu')
DEFINES = re.compile(r'^\s*(:|variable\b|2variable\b|constant\b|2constant\b|value\b|create\b|marker\b)',
                     re.I)
# the defining words that make data (anywhere in a line: 3 constant max)
MAKERS = {'variable', '2variable', 'constant', '2constant', 'value', '2value', 'create',
          'buffer:', 'far-buffer:', 'defer'}
SUMS = re.compile(r'^(screen|sound) [0-9a-f]{8}$')


class Block:
    def __init__(self, text, opts):
        self.text, self.opts = text, opts
        self.pics, self.input, self.expect = [], [], None
        self.file = next((o[5:] for o in opts if o.startswith('file=')), None)
        self.run = 'norun' not in opts and self.file is None
        self.error = 'error' in opts

    def session(self):
        return self.text + ''.join(l + '\n' for l in self.input)


def parse(path):
    """the chapter's ```forth blocks, with their pictures, typed input
    and expected output"""
    blocks, cur, lang, opts = [], None, None, ''
    adjacent = False
    for line in open(path, encoding='utf-8'):
        line = line.rstrip('\n')
        m = FENCE.match(line)
        if cur is None and m and m.group(1):
            cur, lang, opts = [], m.group(1), m.group(2)
            continue
        if cur is not None and line.startswith('```'):
            text = '\n'.join(cur) + '\n'
            if lang == 'forth':
                blocks.append(Block(text, opts.split()))
            elif lang == 'text' and adjacent and blocks[-1].run:
                blocks[-1].expect = text
            adjacent = lang == 'forth'
            cur = None
            continue
        if cur is not None:
            cur.append(line)
            continue
        p, i = PICTURE.match(line), INPUT.match(line)
        if (p or i) and not blocks:
            sys.exit(f'{path}: a picture or input before any forth block')
        if p:
            blocks[-1].pics.append(p.group(1))
        elif i:
            blocks[-1].input.append(i.group(1))
        elif line.strip():
            adjacent = False
    return blocks


def definitions(text, files=()):
    """a block's definitions, for examples/forth-guide: the lines of each
    : ... ; and those that make a VARIABLE, CONSTANT, VALUE or CREATE
    table, with the comment lines before them; not the lines that only
    try words out (3 cube .), nor MARKER's (its word would forget the
    file's own words when run); and an INCLUDE of one of the chapter's
    files (what follows may need it; not a file the chapter writes).
    The lines of only numbers and commas after a CREATE line are its
    table's, and kept with it (chapter 18's sine table)"""
    keep, pending, inside, table = [], [], False, False
    for line in text.split('\n'):
        code = line.split('\\ ')[0] if not line.lstrip().startswith('\\') else ''
        words = code.lower().split()
        if not inside and line.lstrip().startswith('\\'):
            pending.append(line)
            continue
        if table and words and all(re.fullmatch(r'-?\d+|c?,', w) for w in words):
            keep += pending + [line]
            pending = []
            continue
        table = bool(words) and 'create' in words and ':' not in words
        includes = (len(words) == 2 and words[0] == 'include'
                    and words[1] in {f.lower() for f in files})
        if inside or (words and words[0] == ':') or (set(words) & MAKERS) or includes:
            keep += pending + [line]
            pending = []
            if words and words[0] == ':':
                inside = True
            if inside and ';' in words:
                inside = False
        else:
            pending = []
    return '\n'.join(keep) + '\n' if keep else ''


def build():
    """FORTH.PRG's test build, if any source is newer than it"""
    prg = os.path.join(BUILD, 'FORTH.PRG')
    srcs = (glob.glob(os.path.join(ROOT, 'forth', 'src', '*'))
            + glob.glob(os.path.join(ROOT, 'x16-kit', '*', '*.[chsS]')))
    if os.path.exists(prg) and os.path.getmtime(prg) >= max(os.path.getmtime(s) for s in srcs):
        return
    r = subprocess.run([os.path.join(ROOT, 'forth', 'build.sh'), BUILD, '-DFORTH_TEST_FILE',
                        '-Wa,--defsym,FORTH_TEST_STOP=1'], cwd=ROOT, capture_output=True, text=True)
    if r.returncode:
        sys.exit('check_forth_guide: FORTH.PRG failed to build:\n' + r.stdout[-2000:] + r.stderr[-2000:])


def card(d, files, help=False):
    for f in ('FORTH.PRG', 'FORTH.BNK'):
        shutil.copy(os.path.join(BUILD, f), d)
    for f in (HELP_FILES if help else ()):
        shutil.copy(f, d)
    for name, text in files.items():
        open(os.path.join(d, name), 'w', encoding='latin-1').write(text)


def run(text, files, help=False):
    """a session in x16emu: what FORTH.PRG printed between @@BEGIN@@ and
    @@END@@, without the other marker lines and the test build's sums"""
    with tempfile.TemporaryDirectory() as top:
        d = os.path.join(top, 'card')   # the SD card: only what Forth's DIR should list
        os.mkdir(d)
        card(d, files, help)
        open(os.path.join(d, 'TEST.IN'), 'wb').write(text.encode('latin-1'))
        log = os.path.join(top, 'emu.log')
        with open(log, 'wb') as lf:
            p = subprocess.Popen([X16EMU, '-sound', 'none', '-fsroot', d,
                                  '-prg', os.path.join(d, 'FORTH.PRG'), '-run',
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
        return '@@error@@ (no @@END@@ from x16emu)\n'
    got = out.split('@@BEGIN@@', 1)[-1].split('@@END@@', 1)[0].split('\n')[1:]
    return '\n'.join(l for l in got
                     if not (l.startswith('@@') and l.endswith('@@') and l != '@@error@@')
                     and not SUMS.match(l))


def shot(text, files, out_png):
    with tempfile.TemporaryDirectory() as d:
        c = os.path.join(d, 'card')
        os.mkdir(c)
        card(c, files)
        test = os.path.join(d, 'shot.fs')
        open(test, 'wb').write(('\\ @@lines\n' + text).encode('latin-1'))
        # (a picture runs at the X16's own speed, the blocks before it
        # included: chapter 18's zoomed fern takes minutes)
        env = dict(os.environ, X16EMU=X16EMU, EMU_INPUT='TEST.IN')
        env.setdefault('EMU_TIMEOUT', '900')
        subprocess.run([os.path.join(ROOT, 'x16-kit', 'emutest', 'emushot.sh'), c,
                        os.path.join(c, 'FORTH.PRG'), test, out_png],
                       env=env, cwd=ROOT, capture_output=True, check=True)


def main():
    write = '--write' in sys.argv[1:]
    paths = (sorted(glob.glob(os.path.join(GUIDE, '[0-9][0-9]-*.md')))
             + sorted(glob.glob(os.path.join(REFERENCE, '[0-9][0-9]-*.md'))))
    # chapter numbers given (10 16), or ref / ref03: only those, for a
    # quicker check while writing
    only = [a for a in sys.argv[1:] if not a.startswith('--')]
    if only:
        def wanted(p):
            n = os.path.basename(p)[:2]
            if os.path.dirname(p) == REFERENCE:
                return 'ref' in only or 'ref' + n in only
            return n in only
        paths = [p for p in paths if wanted(p)]
    if not paths:
        return
    if not X16EMU:
        for path in paths:
            print(f'skip  forth-guide/{os.path.basename(path)[:-3]} (needs x16emu)')
        return
    build()
    os.makedirs(IMG, exist_ok=True)
    os.makedirs(EXAMPLES, exist_ok=True)
    failed, stale = False, []
    for path in paths:
        ref = os.path.dirname(path) == REFERENCE
        name = os.path.basename(path)[:-3]
        label = ('forth-reference/' if ref else 'forth-guide/') + name
        blocks = parse(path)
        files = {b.file: b.text for b in blocks if b.file}
        runnable = [b for b in blocks if b.run]
        out = run('\\ @@lines\n' + (CLEAR if ref else '')
                  + ''.join(f'.( @@block.{i}) cr\n' + ('@@clear\n' if ref else '') + b.session()
                            for i, b in enumerate(runnable)),
                  files, ref)
        problems = []
        parts = re.split(r'^@@block\.(\d+)\n', out, flags=re.M)
        got = {int(parts[k]): parts[k + 1] for k in range(1, len(parts) - 1, 2)}
        for i, b in enumerate(runnable):
            seg = got.get(i, '')
            if b.error:
                if '@@error@@' not in seg:
                    problems.append('no error from\n      ' + '\n      '.join(lines(b.text)))
            elif '@@error@@' in seg:
                problems.append('error in\n      ' + '\n      '.join(lines(b.text))
                                + '\n    which printed\n      '
                                + '\n      '.join(lines(seg.replace('@@error@@', ''))))
            got[i] = '\n'.join(l.replace('@@error@@', '').rstrip() for l in seg.split('\n')
                               if l.strip() != '@@error@@')
        for i, b in enumerate(runnable):
            if b.expect is None:
                continue
            want, typed = lines(b.expect), list(b.input)
            if typed:
                # The screen shows what is typed, then its Return's new
                # line; the test build reads it from TEST.IN and shows
                # neither, so a line ending in the typed text loses it
                # and runs on into the next (a line that is only the
                # typed text goes).
                kept, k = [], 0
                while k < len(want):
                    l = want[k]
                    t = typed[0].rstrip() if typed else None
                    if t and l.rstrip().endswith(t):
                        typed.pop(0)
                        head = l.rstrip()[:-len(t)]
                        nxt = want[k + 1] if k + 1 < len(want) else ''
                        joined = head + nxt
                        if joined:
                            kept.append(joined)
                        k += 2
                        continue
                    kept.append(l)
                    k += 1
                want = kept
            if lines(got.get(i, '')) != want:
                problems.append('output of\n      ' + '\n      '.join(lines(b.text))
                                + '\n    was\n      ' + '\n      '.join(lines(got.get(i, '')))
                                + '\n    the guide says\n      ' + '\n      '.join(lines(b.expect)))
        if problems:
            failed = True
            print(f'FAIL  {label}')
            for pr in problems:
                print('    ' + pr)
        else:
            print(f'ok    {label}')
        for i, b in enumerate(runnable):
            for pic in b.pics:
                with tempfile.TemporaryDirectory() as d:
                    png = os.path.join(d, 'shot.png')
                    # (147 EMIT: the text cleared, the picture kept: the
                    # chapter's printing isn't in it)
                    shot(''.join(x.session() for x in runnable[:i + 1]) + '147 emit\n',
                         files, png)
                    update(os.path.join(IMG, pic + '.png'), open(png, 'rb').read(), write, stale)
        if ref:   # (no examples, no pictures kept from the reference)
            continue
        defs = [d for d in (definitions(b.text, files) for b in runnable if not b.error) if d]
        if defs:
            text = (f'\\ The words from the Forth guide\'s chapter {name}\n'
                    f'\\ (docs/forth-guide/{name}.md; made by tools/check_forth_guide.py)\n\n'
                    + '\n'.join(defs))
            update(os.path.join(EXAMPLES, name + '.fs'), text.encode('latin-1'), write, stale)
            loaded = run('include ex.fs\n', dict(files, **{'ex.fs': text}))
            if '@@error@@' in loaded:
                failed = True
                print(f'FAIL  forth-guide/{name}: examples/forth-guide/{name}.fs gives an error'
                      '\n      ' + '\n      '.join(lines(loaded.replace('@@error@@', ''))))
        for fname, ftext in files.items():
            update(os.path.join(EXAMPLES, fname), ftext.encode('latin-1'), write, stale)
    for s in stale:
        print(f'stale {s} (tools/check_forth_guide.py --write)')
    sys.exit(1 if failed or stale else 0)


if __name__ == '__main__':
    main()
