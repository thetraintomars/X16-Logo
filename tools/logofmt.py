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
"""
import re
import sys

SPECIAL = set('| ;"\\()[]{}+-*/=<>')
OPS = set('+-*/=<>')
NUMBER = re.compile(r'^(\d+\.?\d*|\.\d+)([eE]\d+)?$')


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


def fmt_lines(lines):
    in_proc = False
    depth = 0
    res = []
    for l in lines:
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
        depth = max(0, depth + net)
        res.append(' ' * ind + t)
    return res


def fmt_text(text):
    lines = text.split('\n')
    if lines and lines[-1] == '':
        lines.pop()
    return '\n'.join(fmt_lines(lines)) + '\n'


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
        new = fmt_text(old)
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
