#!/usr/bin/env python3
"""logofmt.py: format Logo programs the way the editor's F7 does.

A Python copy of lib/LOGOLIB/EDIT.F7.LG, rule for rule, so .lg files in
the repo can be tidied quickly (F7 itself takes about 11 ms a character
on the X16). tools/check_logofmt.sh checks that both give the same text.

  logofmt.py FILE...          rewrite each file in place
  logofmt.py --check FILE...  list the files that would change (exit 1)
  logofmt.py --stdout FILE    print the formatted text

The rules (see EDIT.F7.LG): lines between TO (or .MACRO) and END are
indented by 2, and by 2 more for each [ or { still open from the lines
above; a line starting with ] or } comes back out. Runs of spaces become
one and spaces at the ends go, but text in |bars|, after a backslash,
and comments after ; stay as they are. Outside brackets the operators
+ - * / = < > <= >= <> get a space on each side, except a minus sign
that belongs to what follows it (an array's origin {a b}@-1 too) or
comes straight after ), and except in
quoted words and TO lines. A ~ at the end of a line gets a space before
it.

Unlike F7, which refuses a line past 255 characters, this splits one
(Tim, 2026-12-27), as FIXLINES does: at spaces, into lines of at most
250, each but the last ending with ~; never inside |bars| or after a
backslash; a comment goes on in a line of its own starting with ;.
Each new line gets the indent F7 gives it, so F7 leaves the result
alone. A run with no space to split at is left long, with a warning
(past 255 F7 and the editor's keys refuse it, past 510 LOAD does).
"""
import re
import sys

SPECIAL = set('| ;"\\()[]{}+-*/=<>')
OPS = set('+-*/=<>')
NUMBER = re.compile(r'^(\d+\.?\d*|\.\d+)([eE]\d+)?$')
KEYS_MAX = 255   # F7, F1 F8 F9 work on lines of up to this
LOAD_MAX = 510   # LOAD and F2 read lines of up to this
WRAP = 250       # a long line is split into lines of at most this


def scan(l, depth, ops):
    """[tidied text, brackets opened minus closed, ] or } before anything]"""
    out = ''
    net = lead = 0
    front, bar, gap, q, cmt = True, False, False, False, False
    n = len(l)
    i = 0
    while i < n:
        c = l[i]
        if not bar and c not in SPECIAL:
            if gap:
                if out:
                    out += ' '
                gap = False
            out += c
            front = False
        elif bar:
            out += c
            if c == '|':
                bar = False
        elif c == ' ':
            gap, q = True, False
        elif ops and not q and c in OPS and depth + net < 1:
            # an operator to space (EDIT.F7.OP)
            p = out[-1] if out else ''
            front = False
            if c == '-' and unary(out, gap, l, i, p):
                if gap and out:
                    out += ' '
                gap = False
                out += c
            else:
                if out:
                    out += ' '
                out += c
                if i < n - 1:
                    nx = l[i + 1]
                    if (c == '<' and nx in '=>') or (c == '>' and nx == '='):
                        out += nx
                        i += 1
                gap = True
        else:
            if gap and out:
                out += ' '
            gap = False
            if c == ';':
                cmt = True
                out += l[i:]
                i = n
            else:
                out += c
                if c == '|':
                    bar = True
                if c == '"':
                    q = True
                if c in '()[]{}':
                    q = False
                if c == '\\' and i < n - 1:
                    i += 1
                    out += l[i]
                if c in '[{':
                    net += 1
                if c in ']}':
                    net -= 1
                    if front:
                        lead += 1
                else:
                    front = False
        i += 1
    if not cmt and not bar and len(out) > 1 and out[-1] == '~':
        if out[-2] not in ' \\':
            out = out[:-1] + ' ~'
    return out, net, lead


def unary(out, gap, l, i, p):
    """is this minus sign one to leave as it is? (EDIT.F7.UNARY)"""
    if not out:
        return True
    if gap:
        if i == len(l) - 1:
            return False
        return l[i + 1] != ' '
    if p in '()[{+-*/=<>@':   # @: {a b}@-1
        return True
    if p in 'eE':
        return bool(NUMBER.match(tok(out) + '0'))
    return False


def tok(out):
    """the end of out after its last space or bracket (1e of 1e-5)"""
    k = ''
    for ch in reversed(out):
        if ch in '()[]{} ':
            break
        k = ch + k
    return k


def pieces(t):
    """t cut at the spaces it may be split at: [piece, in a comment]"""
    res = []
    cur, bar, esc, cmt, pcmt = '', False, False, False, False
    for c in t:
        if c == ' ' and not bar and not esc:
            res.append((cur, pcmt))
            cur, pcmt = '', cmt
            continue
        cur += c
        if esc:
            esc = False
        elif c == '\\':
            esc = True
        elif c == '|':
            bar = not bar
        elif c == ';' and not bar:
            cmt = True
    res.append((cur, pcmt))
    return res


def lead_of(ps):
    """how many ] or } the pieces ps start with, before anything else
    (scan's lead for a line made of them)"""
    k = 0
    for piece, _ in ps:
        for c in piece:
            if c not in ']}':
                return k
            k += 1
    return k


def wrap(t, in_proc, depth):
    """t (tidied, depth open before it) as lines of at most WRAP, each
    indented as F7 indents it: [lines, depth after]"""
    out = []
    line = None
    ps = pieces(t)
    for k, (piece, pcmt) in enumerate(ps):
        if line is None:
            ind = (2 if in_proc else 0) + 2 * max(0, depth - lead_of(ps[k:]))
            line = ' ' * ind + piece
            continue
        fits = len(line) + 1 + len(piece) + (0 if pcmt else 2) <= WRAP
        if fits or len(piece) + 2 * depth + 4 > WRAP:
            line += ' ' + piece   # (a piece too long for any line stays)
            continue
        if pcmt:
            out.append(line)
            piece = '; ' + piece
        else:
            out.append(line + ' ~')
        depth = max(0, depth + scan(out[-1].lstrip(' '), depth, False)[1])
        ind = (2 if in_proc else 0) + 2 * max(0, depth - lead_of([(piece, pcmt)] + ps[k + 1:]))
        line = ' ' * ind + piece
    out.append(line)
    depth = max(0, depth + scan(line.lstrip(' '), depth, False)[1])
    return out, depth


def fmt_lines(lines, warn=None):
    """one entry per line of lines: the line formatted, or, for a line
    past KEYS_MAX, the lines it is split into, joined by newlines.
    warn, a list, gets [line number, length] for each still too long."""
    in_proc = False
    depth = 0
    res = []
    for num, l in enumerate(lines, 1):
        t, net, lead = scan(l, depth, True)
        if not t:
            res.append('')
            continue
        w = t.split(' ', 1)[0].lower() if t[0] in 'tTeE.' else ''
        if w in ('to', '.macro'):
            in_proc, depth = True, 0
            res.append(scan(l, depth, False)[0])
            continue
        if w == 'end':
            in_proc, depth = False, 0
            res.append(t)
            continue
        ind = (2 if in_proc else 0) + 2 * max(0, depth - lead)
        if ind + len(t) > KEYS_MAX:
            split, depth = wrap(t, in_proc, depth)
            res.append('\n'.join(split))
            if warn is not None:
                warn.extend([num, len(x)] for x in split if len(x) > KEYS_MAX)
            continue
        depth = max(0, depth + net)
        res.append(' ' * ind + t)
    return res


def fmt_text(text, warn=None):
    lines = text.split('\n')
    if lines and lines[-1] == '':
        lines.pop()
    return '\n'.join(fmt_lines(lines, warn)) + '\n'


def main(argv):
    mode = 'write'
    if argv and argv[0] in ('--check', '--stdout'):
        mode = argv.pop(0)[2:]
    if not argv:
        print(__doc__.split('\n\n')[2], file=sys.stderr)
        return 2
    changed = 0
    for path in argv:
        with open(path, encoding='latin-1', newline='') as f:
            old = f.read()
        warn = []
        new = fmt_text(old, warn)
        for num, n in warn:
            why = 'LOAD and F2 refuse it' if n > LOAD_MAX else \
                "F7 and the editor's F1 F8 F9 refuse it"
            print('%s:%d: a line of %d characters with no space to split at: %s'
                  % (path, num, n, why), file=sys.stderr)
        if mode == 'stdout':
            sys.stdout.buffer.write(new.encode('latin-1'))
        elif new != old:
            changed += 1
            if mode == 'check':
                print(path)
            else:
                with open(path, 'w', encoding='latin-1', newline='') as f:
                    f.write(new)
    return 1 if mode == 'check' and changed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
