#!/usr/bin/env python3
"""make_vscode.py: the VS Code grammar and themes for X16 Logo.

Writes editors/vscode/syntaxes/x16logo.tmLanguage.json, a TextMate
grammar, and the two colour themes in editors/vscode/themes. The names it knows come from where Logo itself gets them, so
they stay in step:

  src/prims/prims.def          every primitive
  docs/reference/NN-*.md       which group each name is in ("### NAME,
                               ALIAS" headings): control (06), the
                               turtle and screen (10-12), sound (13)
  lib/LOGOLIB/INDEX.TXT        the library's procedures (LIBRARY's list)

A name is highlighted as one of keyword.control (choosing, repeating,
TO and END ...), support.function.turtle, support.function.sound or
support.function.builtin; a library procedure is scoped
support.other.library as well, so a theme can set it apart (the X16
Logo themes make it italic). Everything else in the grammar (comments,
"words, :names, |bars|, numbers, templates' ? and #, {arrays}@0, the
operators, ~ at a line's end) is written out below.

The themes take their colours from the X16's own first 16 (VERA's
defaults, src/hal/host/hal_host.c), a few lightened so every kind of
token reads at 4.5:1 or better on the background: "X16 Logo" on a dark
navy, "X16 Logo Classic" on the X16's blue (colour 6, #0000AA), white
text, as the X16 starts up.

  make_vscode.py [--check]   --check: fail if the files are out of date
"""
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXT = os.path.join(ROOT, 'editors', 'vscode')
OUT = os.path.join(EXT, 'syntaxes', 'x16logo.tmLanguage.json')

# what ends a word in code: a space, a bracket, a comment, an operator
DELIM = r'\s\[\]\(\)\{\};+\-*/=<>'
BEFORE = r'(?<![^' + DELIM + r'])'      # start of line, or after a DELIM
AFTER = r'(?![^' + DELIM + r'])'        # end of line, or a DELIM next
WORD = r'[^' + DELIM + r'"|\\]'          # one plain character of a name

# names that act as control flow whatever reference file they're in
CONTROL_EXTRA = {'to', 'end', '.macro', '.defmacro', 'define', 'output',
                 'op', 'stop'}
# in the control reference, but values and housekeeping, not flow
NOT_CONTROL = {'timer', 'resettimer', 'resett', 'lasterror', 'error',
               'repcount', 'bye'}
# reference headings that aren't procedures ("kit", a pattern track)
NOT_NAMES = {'kit'}
NAMED = re.compile(r'^[a-z0-9.?]*[a-z][a-z0-9.?]*$')   # no operators, { or `


def prims():
    names = set()
    for line in open(os.path.join(ROOT, 'src', 'prims', 'prims.def')):
        m = re.match(r'^[A-Z0-9]+\("([^"]+)"', line)
        if m:
            names.add(m.group(1).lower())
    return names


def groups():
    """name -> reference file number"""
    where = {}
    for path in sorted(glob.glob(os.path.join(ROOT, 'docs', 'reference',
                                              '[0-9][0-9]-*.md'))):
        n = int(os.path.basename(path)[:2])
        for line in open(path):
            if line.startswith('### '):
                for name in line[4:].split(','):
                    where.setdefault(name.strip().lower(), n)
    return where


def library():
    lines = open(os.path.join(ROOT, 'lib', 'LOGOLIB', 'INDEX.TXT')).read()
    return {l.strip().lower() for l in lines.splitlines()[0::2] if l.strip()}


def alternation(names):
    # longest first, so a name is never cut short by one it starts with
    return '|'.join(re.escape(n) for n in sorted(names, key=lambda n: (-len(n), n)))


def build():
    where = groups()
    lib = library()
    known = {n for n in prims() | set(where) | lib | CONTROL_EXTRA
             if NAMED.match(n) and n not in NOT_NAMES | {'true', 'false'}}
    kinds = {'control': set(), 'turtle': set(), 'sound': set(),
             'builtin': set()}
    for n in known:
        g = where.get(n)
        if n in CONTROL_EXTRA or (g == 6 and n not in NOT_CONTROL):
            kinds['control'].add(n)
        elif g in (10, 11, 12):
            kinds['turtle'].add(n)
        elif g == 13:
            kinds['sound'].add(n)
        else:
            kinds['builtin'].add(n)
    scope = {'control': 'keyword.control.x16logo',
             'turtle': 'support.function.turtle.x16logo',
             'sound': 'support.function.sound.x16logo',
             'builtin': 'support.function.builtin.x16logo'}

    names = []
    for kind in ('control', 'turtle', 'sound', 'builtin'):
        for in_lib in (True, False):
            group = {n for n in kinds[kind] if (n in lib) == in_lib}
            if group:
                name = scope[kind]
                if in_lib:
                    name += ' support.other.library.x16logo'
                names.append({
                    'name': name,
                    'match': '(?i)' + BEFORE + '(?:' + alternation(group) + ')' + AFTER,
                })

    word_tail = r'(?:\|[^|]*\|?|\\.|' + WORD + r')*'
    grammar = {
        '$schema': 'https://raw.githubusercontent.com/martinring/tmlanguage/master/tmlanguage.json',
        'name': 'X16 Logo',
        'scopeName': 'source.x16logo',
        'comment': 'Made by tools/make_vscode.py: edit that, not this.',
        'fileTypes': ['lg', 'LG'],
        'patterns': [
            {'include': '#comment'},
            {'include': '#definition'},
            {'include': '#end'},
            {'include': '#code'},
        ],
        'repository': {
            'comment': {
                'match': r';.*$',
                'name': 'comment.line.semicolon.x16logo',
            },
            'definition': {
                'comment': 'TO name :input [:input default] [:rest] number',
                'begin': r'(?i)^\s*(to|\.macro)\s+(' + WORD + r'(?:\\.|' + WORD + r')*)',
                'beginCaptures': {
                    '1': {'name': 'keyword.control.definition.x16logo storage.type.function.x16logo'},
                    '2': {'name': 'entity.name.function.x16logo'},
                },
                'end': r'$',
                'name': 'meta.definition.procedure.x16logo',
                'patterns': [
                    {'include': '#comment'},
                    {'include': '#continuation'},
                    {'match': r':' + WORD + word_tail,
                     'name': 'variable.parameter.x16logo'},
                    {'include': '#brackets'},
                    {'include': '#code'},
                ],
            },
            'end': {
                'match': r'(?i)^\s*(end)' + AFTER,
                'captures': {'1': {'name': 'keyword.control.definition.x16logo storage.type.function.x16logo'}},
            },
            'continuation': {
                'match': r'~\s*$',
                'name': 'constant.character.escape.continuation.x16logo',
            },
            'code': {
                'patterns': [
                    {'include': '#comment'},
                    {'include': '#continuation'},
                    {'include': '#quoted'},
                    {'include': '#variable'},
                    {'include': '#bars'},
                    {'include': '#escape'},
                    {'include': '#number'},
                    {'include': '#constant'},
                    {'include': '#template'},
                    {'include': '#brackets'},
                    {'include': '#operator'},
                    {'include': '#names'},
                ],
            },
            'quoted': {
                'comment': 'a quoted word runs to a space, a bracket or ; (operators are part of it)',
                'match': r'"(?:\|[^|]*\|?|\\.|[^\s\[\]\(\)\{\};|\\])*',
                'name': 'string.unquoted.word.x16logo',
            },
            'variable': {
                'match': r':' + WORD + word_tail,
                'name': 'variable.other.x16logo',
            },
            'bars': {
                'match': r'\|[^|]*\|?',
                'name': 'string.quoted.other.bars.x16logo',
            },
            'escape': {
                'match': r'\\.',
                'name': 'constant.character.escape.x16logo',
            },
            'number': {
                'match': BEFORE + r'(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?' + AFTER,
                'name': 'constant.numeric.x16logo',
            },
            'constant': {
                'match': r'(?i)' + BEFORE + r'(?:true|false)' + AFTER,
                'name': 'constant.language.boolean.x16logo',
            },
            'template': {
                'comment': "a template's slots: ? ?1 ?2 ... ?REST, and # (FOREACH's position)",
                'match': r'(?i)' + BEFORE + r'(?:\?(?:rest|\d+)?|#)' + AFTER,
                'name': 'variable.language.template.x16logo',
            },
            'brackets': {
                'patterns': [
                    {'match': r'[\[\]]', 'name': 'punctuation.section.list.x16logo'},
                    {'match': r'\{', 'name': 'punctuation.section.array.x16logo'},
                    {'match': r'(\})(@-?\d+)?',
                     'captures': {
                         '1': {'name': 'punctuation.section.array.x16logo'},
                         '2': {'name': 'constant.numeric.origin.x16logo'},
                     }},
                    {'match': r'[()]', 'name': 'punctuation.section.parens.x16logo'},
                ],
            },
            'operator': {
                'match': r'<=|>=|<>|[+\-*/=<>]',
                'name': 'keyword.operator.x16logo',
            },
            'names': {'patterns': names},
        },
    }
    return json.dumps(grammar, indent=2) + '\n'


# token colours: X16 colours 7 yellow, 10 light red, 8 orange, 3 cyan,
# 13 light green, 5 green, 14 light blue (lightened), 4 purple (lightened)
THEMES = {
    'x16logo-dark': {
        'name': 'X16 Logo', 'bg': '#0B0B33', 'panel': '#07071F',
        'line': '#16164A', 'select': '#2A2A7A', 'text': '#E6E6F0',
        'comment': '#8C8CB4', 'control': '#EEEE77', 'defn': '#FF7777',
        'var': '#DD8855', 'word': '#AAFFEE', 'num': '#E070E0',
        'builtin': '#AAFF66', 'turtle': '#00CC55', 'sound': '#55AAFF',
        'op': '#BBBBBB', 'cursor': '#AAFFEE',
    },
    'x16logo-classic': {
        'name': 'X16 Logo Classic', 'bg': '#0000AA', 'panel': '#000077',
        'line': '#1111BB', 'select': '#3344DD', 'text': '#FFFFFF',
        'comment': '#AAAADD', 'control': '#EEEE77', 'defn': '#FF9999',
        'var': '#FFAA77', 'word': '#AAFFEE', 'num': '#FFAAFF',
        'builtin': '#AAFF66', 'turtle': '#33EE77', 'sound': '#AADDFF',
        'op': '#DDDDDD', 'cursor': '#FFFFFF',
    },
}


def theme(t):
    def rule(name, scope, colour, style=None):
        r = {'name': name, 'scope': scope, 'settings': {'foreground': t[colour]}}
        if style:
            r['settings']['fontStyle'] = style
        return r
    tokens = [
        rule('Comments', 'comment', 'comment', 'italic'),
        rule('Control: IF, REPEAT, TO, END ...', 'keyword.control', 'control', 'bold'),
        rule('Procedure being defined', 'entity.name.function', 'defn', 'bold'),
        rule(':names and inputs', ['variable.other', 'variable.parameter'], 'var'),
        rule('Template slots: ? ?1 ?REST #', 'variable.language', 'defn', 'italic'),
        rule('"words and |bars|', ['string.unquoted', 'string.quoted'], 'word'),
        rule('Numbers, TRUE and FALSE', ['constant.numeric', 'constant.language'], 'num'),
        rule('Backslash, ~ at a line\'s end', 'constant.character.escape', 'defn'),
        rule('Primitives', 'support.function.builtin', 'builtin'),
        rule('Turtle and screen', 'support.function.turtle', 'turtle'),
        rule('Sound', 'support.function.sound', 'sound'),
        rule('Operators and brackets', ['keyword.operator', 'punctuation'], 'op'),
        {'name': 'Library procedures', 'scope': 'support.other.library',
         'settings': {'fontStyle': 'italic'}},
    ]
    colors = {
        'editor.background': t['bg'],
        'editor.foreground': t['text'],
        'editor.lineHighlightBackground': t['line'],
        'editor.selectionBackground': t['select'],
        'editorCursor.foreground': t['cursor'],
        'editorLineNumber.foreground': t['comment'],
        'editorLineNumber.activeForeground': t['text'],
        'editorIndentGuide.background1': t['line'],
        'editorBracketMatch.border': t['word'],
        'editorWhitespace.foreground': t['select'],
        'sideBar.background': t['panel'],
        'sideBar.foreground': t['text'],
        'activityBar.background': t['panel'],
        'activityBar.foreground': t['text'],
        'statusBar.background': t['panel'],
        'statusBar.foreground': t['text'],
        'titleBar.activeBackground': t['panel'],
        'titleBar.activeForeground': t['text'],
        'tab.activeBackground': t['bg'],
        'tab.inactiveBackground': t['panel'],
        'tab.activeForeground': t['text'],
        'tab.inactiveForeground': t['comment'],
        'editorGroupHeader.tabsBackground': t['panel'],
        'panel.background': t['panel'],
        'terminal.background': t['panel'],
        'terminal.foreground': t['text'],
        'input.background': t['line'],
        'dropdown.background': t['line'],
        'list.activeSelectionBackground': t['select'],
        'list.hoverBackground': t['line'],
        'focusBorder': t['word'],
    }
    return json.dumps({
        '$schema': 'vscode://schemas/color-theme',
        'name': t['name'],
        'type': 'dark',
        'comment': 'Made by tools/make_vscode.py: edit that, not this.',
        'colors': colors,
        'tokenColors': tokens,
        'semanticHighlighting': False,
    }, indent=2) + '\n'


def main():
    files = {OUT: build()}
    for key, t in THEMES.items():
        files[os.path.join(EXT, 'themes', key + '-color-theme.json')] = theme(t)
    if '--check' in sys.argv[1:]:
        bad = [p for p, text in files.items()
               if not os.path.exists(p) or open(p).read() != text]
        for p in bad:
            print('make_vscode.py: %s is out of date' % os.path.relpath(p, ROOT))
        return 1 if bad else 0
    for p, text in files.items():
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'w') as f:
            f.write(text)
    return 0


if __name__ == '__main__':
    sys.exit(main())
