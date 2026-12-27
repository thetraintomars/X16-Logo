# X16 Logo for VS Code

Syntax highlighting for X16 Logo programs (`.lg`), the F7 formatter,
two colour themes in the X16's own colours, and a few snippets.

- **Highlighting**: comments, `TO`/`END` and the procedure's name and
  inputs, `"words`, `:names`, `|bars|`, numbers, `{arrays}@0`, the
  template slots `?`, `?1`, `?REST` and `#`, operators, and `~` at the
  end of a line. Primitives are coloured by group: control (IF, REPEAT
  ...), the turtle and screen, sound, and the rest; library procedures
  (LOGOLIB) are shown in italics by the X16 Logo themes.
- **Formatter**: *Format Document* (Shift+Option+F) and *Format
  Selection* tidy a program exactly as F7 does in the X16's editor:
  2 spaces inside `TO ... END` and for each open `[` or `{`, single
  spaces, spaces around the operators outside brackets. Text in
  `|bars|`, after a backslash and in comments stays as it is. To format
  on every save, set `"editor.formatOnSave": true` for `[x16logo]`.
  Unlike F7, it also splits a line longer than 255 characters, which
  the X16's editor keys refuse, into lines of at most 250: at spaces,
  each but the last ending with `~`, and a comment carried on in a
  line starting with `;`, as FIXLINES does. A line with no space to
  split at is left as it is, with a warning.
- **Themes**: *X16 Logo* (dark navy) and *X16 Logo Classic* (white on
  the X16's start-up blue). The grammar uses the usual scope names, so
  other themes colour it too.
- **Editing**: `;` toggles comments (Cmd+/), brackets and bars close
  themselves, lines inside `TO ... END` and open `[` indent by 2 as F7
  does, and procedures fold.

## Installing

From the repository root, link the folder into VS Code's extensions and
reload the window:

```sh
ln -s "$PWD/editors/vscode" ~/.vscode/extensions/x16-logo
```

Then choose a theme with *Preferences: Color Theme*. To use a theme only
for Logo files, keep your usual theme and pick the X16 one per window,
or copy its `tokenColors` into `editor.tokenColorCustomizations`.

To make a `.vsix` to share: `cd editors/vscode && npx @vscode/vsce package`.

## Changing it

The formatter, `logofmt.js`, is a copy of `tools/logofmt.py`, which is
a copy of `lib/LOGOLIB/EDIT.F7.LG`: change all three together.
`tools/check_logofmt.sh` checks they agree (`node logofmt.js FILE`
prints a file formatted).

The grammar and themes are made by `tools/make_vscode.py`, from
`src/prims/prims.def`, the reference (`docs/reference`) and
`lib/LOGOLIB/INDEX.TXT`, so a new primitive or library procedure is
highlighted once the script is run again. Edit the script, not the
JSON; `make test` fails if the files are out of date.
