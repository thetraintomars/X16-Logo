#!/usr/bin/env python3
"""make_help.py: HELP's text and index, from the reference.

Reads docs/reference/NN-*.md and writes lib/LOGOLIB/HELP.TXT (every entry
as plain text, one after another) and lib/LOGOLIB/HELP.IDX (where each
name's entry is), which HELP (LOGOLIB/HELP.LG) reads with SETREADPOS: one
file to open, no folder of hundreds of small files, and no trouble with
names like macro? or .setfirst on the SD card.

A reference file is "# Title", then sections; each entry is a heading
"### NAME, ALIAS, ..." and its text, up to the next heading. In the help
text: prose is joined into one line a paragraph (the screen wraps it,
at 40 or 80 columns), code is indented by 2, and what a ```text block
shows is indented by 2 after "; ", as a comment. Code and output lines
must fit 40 columns (checked here). READRAWLINE reads at most 255
characters, so a longer paragraph is split at spaces into lines of up
to PART, each but the last ending with a space: HELP types such a line
without ending it, so the paragraph still wraps as one. Nothing else
ends with a space (code and output lines are stripped).

HELP.IDX: line 1 is a list of 28 byte offsets in HELP.IDX itself, where
the names starting with a, b, ... z, anything else, and the end, begin.
Then two lines a name: the name (lower case), and its entry's byte
offset in HELP.TXT and its number of lines. The names "0" (the list of
groups) and "1", "2", ... (a group's commands) are entries too.

With --forth, the same for X16 Forth's HELP (edit18.c's help prelude):
docs/forth-reference/NN-*.md into forth/help/FHELP.TXT and FHELP.IDX,
in the same format. There an entry's heading names its words in
backticks, "### `DUP`" or "### `FD` `FORWARD`" (Forth's names have
commas and other marks in them, and no spaces), and code may be 64
columns wide (FORTH.PRG's screen is 80).

  make_help.py [--check] [--forth]   --check: fail if the files are out of date
"""
import glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FORTH = '--forth' in sys.argv[1:]
if FORTH:
    REF = os.path.join(ROOT, 'docs', 'forth-reference')
    TXT = os.path.join(ROOT, 'forth', 'help', 'FHELP.TXT')
    IDX = os.path.join(ROOT, 'forth', 'help', 'FHELP.IDX')
    WIDTH = 64
else:
    REF = os.path.join(ROOT, 'docs', 'reference')
    TXT = os.path.join(ROOT, 'lib', 'LOGOLIB', 'HELP.TXT')
    IDX = os.path.join(ROOT, 'lib', 'LOGOLIB', 'HELP.IDX')
    WIDTH = 40
PART = 250   # a paragraph's lines, so READRAWLINE (255 at most) reads each

problems = []
USAGE = re.compile(r'^`[^`].*`$|^``.*``$')


def plain(s):
    s = re.sub(r'<!--.*?-->', '', s)
    s = re.sub(r'\[([^\]]+)\]\([^)]*\)', r'\1', s)   # links: their text
    s = re.sub(r'``\s?(.*?)\s?``', lambda m: m.group(1).replace('`', '\0'), s)
    s = s.replace('**', '').replace('`', '').replace('\0', '`')
    s = s.replace('\\|', '|')
    return s


def parts(text, where):
    """a paragraph as lines of up to PART, each but the last ending with
    a space (HELP: "more follows")"""
    lines = []
    while len(text) > PART:   # split at the last space that fits
        cut = text.rfind(' ', 0, PART)
        if cut <= 0:
            problems.append(f'{where}: no space to split at: {text[:40]}')
            break
        lines.append(text[:cut + 1])
        text = text[cut + 1:]
    lines.append(text)
    return lines


def render(body, where):
    """an entry's markdown as help lines"""
    out, para, fence = [], [], None

    def flush():
        if para:
            out.extend(parts(' '.join(para), where))
            para.clear()
    for line in body:
        if fence is not None:
            if line.startswith('```'):
                fence = None
                continue
            text = ('  ' if fence != 'text' else '  ; ') + line
            if len(text.rstrip()) > WIDTH:
                problems.append(f'{where}: wider than {WIDTH}: {line}')
            out.append(text.rstrip())
            continue
        if line.startswith('```'):
            flush()
            fence = 'text' if line[3:].startswith('text') else 'logo'
            continue
        t = plain(line).strip()
        if not t:
            flush()
            if out and out[-1] != '':
                out.append('')
            continue
        if t.startswith('- ') or t.startswith('| '):
            flush()
        if USAGE.match(line):
            # a usage line: each form on a line of its own
            flush()
            out.extend(plain(f).strip() for f in line.split(' · '))
            continue
        para.append(t)
    flush()
    while out and out[-1] == '':
        out.pop()
    return out


def main():
    check = '--check' in sys.argv[1:]
    groups, entries = [], []   # entries: (names, lines)
    for path in sorted(glob.glob(os.path.join(REF, '[0-9][0-9]-*.md'))):
        title, cur, body, members = None, None, [], []
        rel = os.path.relpath(path, ROOT)

        def close():
            if cur:
                head = (' ' if FORTH else ', ').join(n.upper() for n in cur)
                entries.append((cur, [head] + render(body, rel)))
                if FORTH:   # every word: Forth's entries share few names
                    members.extend(cur)
                else:
                    members.append(cur[0])
        for line in open(path, encoding='utf-8'):
            line = line.rstrip('\n')
            if line.startswith('# ') and title is None:
                title = re.sub(r'^\d+\.\s*', '', line[2:]).strip()
                continue
            if line.startswith('### ') and not line.startswith('#### '):
                close()
                if FORTH:   # the names in backticks
                    cur = [n.lower() for n in re.findall(r'`([^`]+)`', line[4:])]
                else:
                    cur = [n.strip().lower() for n in line[4:].split(',') if n.strip()]
                body = []
                continue
            if line.startswith('## ') or line.startswith('# '):
                close()
                cur, body = None, []
                continue
            if cur is not None:
                body.append(line)
        close()
        groups.append((title, members))
    # the list of groups, and each group's names
    if FORTH:
        contents = ['X16 FORTH HELP',
                    "Type HELP and a word's name, such as HELP DUP or HELP DO, or HELP and a number for a group's words (in Logo with Forth, FORTHHELP \"DUP or FORTHHELP 7):", '']
        one = 'Type HELP and a name for one of them (in Logo, FORTHHELP "name).'
    else:
        contents = ['X16 LOGO HELP',
                    'Type HELP "name for a command, such as HELP "FD or HELP "MAP, or HELP and a number for a group\'s commands:', '']
        one = 'Type HELP "name for one of them.'

    for i, (title, members) in enumerate(groups, 1):
        contents.append(f'{i:2} {title}')
        entries.append(([str(i)], [f'{i}. {title.upper()}',
                                   *parts((' ' if FORTH else ', ').join(m.upper() for m in members), f'group {i}'),
                                   '', one]))
    entries.append((['0'], contents))
    for names, ls in entries:   # what READRAWLINE can read
        for l in ls:
            if len(l.encode('latin-1')) > 255:
                problems.append(f'{names[0]}: a line past 255 characters: {l[:40]}')
    # HELP.TXT
    txt, where = bytearray(), {}
    for names, ls in entries:
        start = len(txt)
        for l in ls:
            txt += l.encode('latin-1') + b'\n'
        txt += b'\n'
        for n in names:
            if n in where:
                problems.append(f'{n}: two entries')
            where[n] = (start, len(ls) + 1)

    def bucket(n):
        return ord(n[0]) - 97 if 'a' <= n[0] <= 'z' else 26
    names = sorted(where, key=lambda n: (bucket(n), n))
    body, offs = [], [None] * 28
    for n in names:
        body.append((bucket(n), f'{n}\n{where[n][0]} {where[n][1]}\n'.encode('latin-1')))
    # line 1's length depends on the offsets: fix it at a width
    head_len = len(('[' + ' '.join(['00000'] * 28) + ']\n').encode())
    pos = head_len
    for b, rec in body:
        if offs[b] is None:
            offs[b] = pos
        pos += len(rec)
    end = pos
    for b in range(27, -1, -1):
        if b == 27 or offs[b] is None:
            offs[b] = end if b == 27 else offs[b + 1]
    head = ('[' + ' '.join('%05d' % o for o in offs) + ']\n').encode()
    assert len(head) == head_len
    idx = head + b''.join(r for _, r in body)
    for p in problems:
        print('make_help:', p, file=sys.stderr)
    if problems:
        sys.exit(1)
    stale = []
    for path, data in ((TXT, bytes(txt)), (IDX, idx)):
        old = open(path, 'rb').read() if os.path.exists(path) else None
        if old != data:
            if check:
                stale.append(os.path.relpath(path, ROOT))
            else:
                open(path, 'wb').write(data)
    if stale:
        print('make_help: out of date (run tools/make_help.py):', ' '.join(stale), file=sys.stderr)
        sys.exit(1)
    print(f'make_help: {len(entries)} entries, {len(where)} names, '
          f'{os.path.basename(TXT)} {len(txt)} bytes, {os.path.basename(IDX)} {len(idx)} bytes')


if __name__ == '__main__':
    main()
