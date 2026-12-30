/* console.h — a text console over the X16's bitmap: text drawn straight
   on VERA's text layer, in a window of rows (all of them, or a strip
   under the graphics), 80 x 60 or 40 x 30; a line editor with history
   (Up, Down); a pager (MORE). Part of x16-kit (MIT licence; see
   README.md). From X16 Logo's console (hal/x16/console.c, hal/con.c),
   which builds from it (src/console_config.h), as X16 Forth does.

   The layouts (UCBLogo's TEXTSCREEN, SPLITSCREEN, FULLSCREEN): text only,
   opaque; the bottom rows of text, the graphics above (the text layer
   transparent there); graphics only (the text kept, invisible, for the
   strip's return at the next prompt). The text is white on blue. */
#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdbool.h>
#include <stdint.h>

#include "console_place.h"

/* output: '\n' a new line ('\r' nothing); every printable character
   its own screen code (ISO mode) */
void con_putc(char c);
void con_puts(const char *s);
void con_putu(uint16_t v); /* unsigned decimal */
void con_puthex8(uint8_t v);

/* keys: the next one, waiting (CON_FRAME each frame); '\n' for Return;
   -1 at the end of the input (a test build's file) */
int con_getc(void);
int con_poll(void); /* not waiting: -1 if none */
#define CON_TIMEOUT (-2)
int con_getc_wait(uint16_t ticks); /* CON_TIMEOUT after ticks 60ths */
bool con_keyp(void);               /* would con_getc have one now? */

/* a line typed, edited (Left Right Home End Ctrl+A Ctrl+E Backspace Del,
   Up Down the history: CON_HISTORY), into buf (NUL-ended): its length,
   -1 at the end of the input, CON_STOP (STOP: Ctrl+C) or CON_EVENT
   (CON_PROMPT_EVENT fired: the text so far in buf, its length in
   con_resume; call again after the program's turn, and it goes on) */
int con_readline(char *buf, uint16_t max);
#define CON_EVENT (-3)
#define CON_STOP (-4)
#define CON_KEY_UP 0x91
#define CON_KEY_DOWN 0x11
#define CON_LONG 0x4000 /* (a test build) the line didn't fit: added to its length */
extern uint16_t con_resume;
bool con_event_quiet(void); /* after CON_EVENT: nothing was printed, so the line is still where it was */
/* Up and Down's history step (console_text.c): *back -1 the line typed */
uint16_t con_recall(int8_t *back, uint8_t key, char *buf, uint16_t max, uint16_t len);
bool con_interactive(void); /* a person types (not a test file) */

/* the layouts */
enum { SCREEN_TEXT, SCREEN_SPLIT, SCREEN_FULL };
void screen_set(uint8_t mode);
uint8_t screen_get(void);
extern uint8_t con_mode;   /* what screen_get gives, for assembly (console.c) */
void screen_split_rows(uint8_t n); /* SPLITSCREEN's rows (twice as many at 80 x 60) */

/* con_init: the console on the text layer as it is (the KERNAL's map),
   all text, cleared, 40 x 30; con_resize: 80 x 60 (wide) or 40 x 30,
   the text cleared (after a screen mode change: VERA's scale 128 or 64) */
void con_init(void);
void con_resize(bool wide);

/* the text window (the strip in SPLITSCREEN): cleared; the cursor's
   place in it, and moved there (false if outside) */
void con_clear_text(void);
void con_cursor(uint8_t *x, uint8_t *y);
bool con_set_cursor(uint16_t x, uint16_t y);
/* any cell of the text layer, and a character's 8x8 shape in its font
   (X16 Logo's tiles) */
void con_cell(uint8_t x, uint8_t y, uint8_t ch, uint8_t attr);
void con_glyph(uint8_t c, const uint8_t rows[8]);

/* MORE (console_text.c): from con_more_start, output pauses each screen
   ("-- more --": Return a line more, Esc, q or STOP stops, any other key
   a page more); con_more_stopped says it was stopped */
extern uint8_t con_more_cols, con_more_rows;
void con_more_start(void);
void con_more_end(void);
bool con_more_pass(char c); /* false: drop c */
bool con_more_stopped(void);

#if defined(CON_TEST_FILE)
void con_test_open(void); /* the test build's input file, at the start */
#endif

#endif
