# console — a text console over the Commander X16's bitmap

Text drawn straight on VERA's text layer (layer 1), over the bitmap
(layer 0), instead of the KERNAL's screen editor, so the text can keep
to a window of rows: all of them, or a strip under the graphics. 80 x 60
or 40 x 30 characters; a line editor with history; a pager. From X16
Logo's console (TEXTSCREEN, SPLITSCREEN, FULLSCREEN, its prompt), which
builds from this folder (its settings: `../../src/console_config.h`); X16
Forth's prompt is to follow (Tim, 2026-12-29: the modern line editor,
not the screen editor's cursor onto any line).

**Status (2026-12-29): done.** Logo's console here, Logo building from
it with every test as before (resident RAM 3 bytes more); X16 Forth's
prompt on it (`../../forth/src/fcon.c`, its settings
`../../forth/src/console_config.h`: the line editor and layouts in its
bank 6, the history in a RAM bank, trails drawn while it waits).

## The layouts and sizes

| Layout | |
|---|---|
| `SCREEN_TEXT` | all the rows, opaque (white on blue) |
| `SCREEN_SPLIT` | the bottom rows (5 at 40 x 30, 10 at 80 x 60: `screen_split_rows`), opaque; the graphics above |
| `SCREEN_FULL` | the text invisible, kept; the strip comes back at the next line read |

`con_resize(wide)`: 80 x 60 (text alone, or over 640x480) or 40 x 30
(over 320x240, where VERA's scale doubles the text with the bitmap).

## The line editor

Typing inserts; Backspace, Del, Left, Right, Home and End (Ctrl+A,
Ctrl+E for keyboards without them); Up and Down the history (the
program's `CON_HISTORY`); Return ends the line; STOP (Ctrl+C) abandons it
(`CON_STOP`). While it waits, `CON_FRAME()` runs once a frame (X16 Logo
draws moving turtles' trails there), and `CON_PROMPT_EVENT()` may end
the wait for the program's turn (`CON_EVENT`, the line kept: Logo's
WHEN).

## The API (console.h)

| | |
|---|---|
| `con_init()`, `con_resize(wide)` | on the KERNAL's text map, all text, cleared; 80 x 60 or 40 x 30 |
| `con_putc(c)`, `con_puts`, `con_putu`, `con_puthex8` | output (`'\n'` a new line) |
| `con_getc()`, `con_poll()`, `con_getc_wait(ticks)`, `con_keyp()` | keys |
| `con_readline(buf, max)` | a line: its length, -1, `CON_STOP` or `CON_EVENT` (`con_resume`, `con_event_quiet`) |
| `screen_set(m)`, `screen_get()`, `screen_split_rows(n)` | the layouts |
| `con_clear_text()`, `con_cursor`, `con_set_cursor`, `con_cell`, `con_glyph` | the window, the cursor, any cell, a character's shape |
| `con_more_start()`, `con_more_end()`, `con_more_pass(c)`, `con_more_stopped()` | MORE: "-- more --" each screen |

## Settings and hooks (console_config.h, optional)

`console_place.h` says what each means: where the code goes
(`CON_LAYOUT_BANK`, `CON_LINEEDIT_BANK`, `CON_RESIZE_SECTION`,
`CON_SPLIT_SECTION`, `CON_RECOLOR_BANK`), and `CON_FRAME`, `CON_PROMPT_EVENT`,
`CON_REDIRECT`, `CON_BEFORE_SCREEN`, `CON_ON_LAYOUT`, `CON_HISTORY`,
`CON_GETIN`, `CON_KEYP`, `CON_UDIV16`, `CON_KERNAL_ONLY`, and a test
build's `CON_TEST_FILE` (`CON_TEST_NAME`, `CON_TEST_IN`, `CON_TEST_OUT`).

## Files

| File | What |
|---|---|
| `console.h`, `console_place.h` | the API; the settings |
| `console.c` | the console (X16, and a PC through console_io.h) |
| `console_text.c` | output helpers, the history's step, MORE (any platform) |
| `console_io.h`, `console_host.c` | VERA, or a PC's array |
| `example/talk.c`, `example/talk.h`, `example/console_config.h` | lines until it scrolls, the split strip, a line edited, the history, STOP, MORE's page, 40 x 30; the text map read back |
| `test/test_console.c` | the same on a PC: both must print `example/tests/talk.expected` |
| `test.sh` | both (`make kit-test` in X16 Logo) |
