# edit — a full-screen text editor for the Commander X16

80 × 60 characters at full resolution, on a text map of its own, so the
program's screen (text, bitmap, sprites) comes back as it was. The text
is a gap buffer of 32 KB in four RAM banks the program lends while it
edits, with an 8 KB clipboard in a fifth. From X16 Logo's EDIT and
EDITFILE, which build from this folder (their settings:
`../../src/edit_config.h`); X16 Forth's EDIT builds from it too.

**Status (2026-12-29): done**, in Tim's two steps: Logo's editor here,
Logo building from it with every test as before (resident RAM 57
bytes smaller); then X16 Forth's `EDIT name` (Tim: files, F2 saving
them; F1 F7 F8 F9 DEFER words; the editor's map at $14400 as Logo's,
Forth's sprite images kept in RAM banks while it is up:
`EDIT_ON_SCREEN` in `../../forth/src/edit_config.h`). edit.c and
edit_screen.c are built for size (`minsize`), whatever the program's
-O.

## Keys

| Key | | Key | |
|---|---|---|---|
| printable | insert | Return | new line |
| Backspace | delete left | Del | delete right |
| arrows | move | Home/End, Ctrl+A/Ctrl+E | start/end of the line |
| PgUp/PgDn | a screen up/down | Tab | spaces to a multiple of 2 |
| F2 | save: keep the changes and leave | F10, Esc, STOP | quit: throw them away |
| F3 | cut the line (again at once: and the next) | F4 | copy the line, down one (again: and the next) |
| F5 | paste the clipboard's lines above the cursor's | F6 | find (either case): Return/Down the next, Up the one before, Esc back |
| F1 F7 F8 F9 | leave for the program's turn (Logo: help, format, load, save as) | F11 F12 | "no use yet" |

A message on the status line goes after 3 seconds or at the next key.

## The API (edit.h)

| | |
|---|---|
| `edbuf_open()` | a new, empty text |
| `ed_op(ED_OP_PUTLINE, s, n)`, `ed_op(ED_OP_LOAD, 0, h)` | a line at the cursor; the rest of open file h |
| `ed_op(ED_OP_START, 0, 0)` | the cursor to the start (after filling) |
| `ed_op(ED_OP_RUN, msg, 0)` | edit: `ED_SAVE` (F2), `ED_QUIT`, or 1, 7, 8, 9 (F1, F7, F8, F9: the screen stays up, "working", `ed_parked` set, until `ED_OP_RUN` again or `ed_screen(false)`) |
| `ED_OP_CURLINE` (n 0: line, 1: column), `ED_OP_GOTO` | where the cursor was when a function key left; to a line |
| `ED_OP_REWIND`, `ED_OP_READLINE` (into p, n bytes), `ED_OP_SAVE` (to file h), `ED_OP_SIZE`, `ED_OP_ROOM` | the text back, a line at a time or to a file; its size; room left |
| `ed_putc(c)` | a character typed into the text (a program's output while it fills it) |
| `ed_screen(on)`, `ed_row(y, s, n, reverse)`, `ed_cursor(x, y, on)`, `ed_up` | the editor's screen, for the program too |
| `ed_host_cells` | on a PC, the screen, for tests |

One entry, `ed_op`, so a program calling from another bank needs one
far stub (X16 Logo: `edit_op`).

## Settings and hooks (edit_config.h, optional)

`edit_place.h` says what each means: `EDIT_BANK` (edit.c and
edit_screen.c's bank), `EDIT_TEXT_BANK0` (the 5 banks lent; default 59,
the top of 512 KB), `EDIT_MAP` (default $14400), the keys
(`EDIT_GETKEY`, `EDIT_GETKEY_WAIT`, `EDIT_TIMEOUT`, `EDIT_KEYP`,
`EDIT_WAIT`; default the KERNAL's GETIN and clock), the files
(`EDIT_FGETC`, `EDIT_FPUTC`), `EDIT_ON_SCREEN(on)` (around the screen
coming up and going), `EDIT_KEYS` (the status line's key list) and on a
PC `EDIT_HOST_SHOW` (an environment variable that prints the screen to
stderr when the editor closes).

## Files

| File | What |
|---|---|
| `edit.h`, `edit_place.h` | the API; the settings |
| `edit.c` | the editor (X16 and PC) |
| `edit_buf.c` | the gap buffer (X16: resident, as it maps RAM banks; PC: an array) |
| `edit_screen.c`, `edit_screen_host.c` | the screen (X16: VERA; PC: an array) |
| `example/write.c`, `example/write.h`, `example/edit_config.h` | a text put in, edited by a script of keys (moving, typing, a function key's message, cut and paste, find, F2), read back with the screen's rows; then F8 leaving with the cursor's place |
| `test/test_edit.c` | the same on a PC: both must print `example/tests/write.expected` |
| `test.sh` | both (`make kit-test` in X16 Logo) |

The test's keys come from a script, so the KERNAL key defaults are
tried by hand (X16 Forth uses its own key reader).
