/* edit.h — a full-screen text editor for the Commander X16: 80 x 60
   characters, nano-style, its text a gap buffer of 32 KB in RAM banks
   with an 8 KB clipboard. Part of x16-kit (MIT licence; see README.md).
   From X16 Logo's EDIT and EDITFILE, which build from it (their
   settings: ../../src/edit_config.h), as X16 Forth's EDIT does.

   The program fills the text (ED_OP_PUTLINE, or ED_OP_LOAD from a
   file), runs the editor (ED_OP_RUN) and reads the text back
   (ED_OP_READLINE, or ED_OP_SAVE to a file). Everything goes through
   one entry, ed_op, so a program reaching it from another bank needs
   one far stub. The keys are README.md's. */
#ifndef EDIT_H
#define EDIT_H

#include <stdbool.h>
#include <stdint.h>

#include "edit_place.h"

enum {
    ED_OP_RUN,       /* edit the text on the editor's screen, p the status
                        line's message (or 0): ED_QUIT, ED_SAVE, or 1, 7,
                        8, 9 for F1, F7, F8, F9 (the program's turn: the
                        editor's screen stays up, saying it is working,
                        until ED_OP_RUN again or ed_screen(false)) */
    ED_OP_START,     /* cursor to the start (after filling) */
    ED_OP_ROOM,      /* the buffer isn't nearly full */
    ED_OP_REWIND,    /* read from the start */
    ED_OP_READLINE,  /* the next line into p (n bytes, ending 0); its
                        length, -1 at the end; a longer line is cut to fit
                        and ED_LONG added to the length, so the caller can
                        say so */
    ED_OP_LOAD,      /* the rest of open file n into the text */
    ED_OP_SAVE,      /* the text out to file n (with a last new line); 0:
                        writing failed */
    ED_OP_CURLINE,   /* the cursor's line (from 1) when F1/F7/F8/F9 left;
                        n 1: its column (from 0) */
    ED_OP_PUTLINE,   /* one more line (p, n bytes) at the cursor */
    ED_OP_GOTO,      /* cursor to the start of line n (from 1) */
    ED_OP_SIZE,      /* the text's length in bytes, and a last new line */
};
#define ED_QUIT 0     /* ED_OP_RUN: F10, Esc or STOP (or the end of input) */
#define ED_SAVE 255   /* F2 */
#define ED_LONG 0x4000

int ed_op(uint8_t op, char *p, uint16_t n);
/* a new, empty text (cursor at the start), its banks from EDIT_TEXT_BANK0 */
void edbuf_open(void);
/* one character typed into the text at the cursor (a program's output
   while it fills the text); a full buffer drops it */
void ed_putc(char c);

/* the editor's screen (edit_screen.c; edit_screen_host.c on a PC): the
   editor uses these, a program may too. ed_screen(true) shows 80 x 60
   text on a map of its own at EDIT_MAP (layer 1 at full resolution, the
   graphics layer and sprites hidden); false puts every register back,
   so the program's screen comes back as it was. */
#define ED_COLS 80
#define ED_ROWS 60
void ed_screen(bool on);
void ed_row(uint8_t y, const char *s, uint8_t n, bool reverse);
void ed_cursor(uint8_t x, uint8_t y, bool on);
extern uint8_t ed_up;     /* the editor's screen is showing */
extern uint8_t ed_parked; /* F1/F7/F8/F9 left it showing (the program's turn) */
#if !defined(__mos__)
extern char ed_host_cells[ED_ROWS][ED_COLS]; /* the PC's screen, for tests */
#endif

/* the gap buffer (edit_buf.c, resident: it switches RAM banks): the
   text before the cursor at [0, ed_gs), after it at [ed_ge, ED_SIZE);
   the clipboard from ED_CLIP */
#define ED_BANKS 5
#define ED_SIZE ((uint16_t)(4 * 8192u - 1))
#define ED_CLIP ((uint16_t)(4 * 8192u))
#define ED_CLIP_SIZE 8192u
extern uint16_t ed_gs, ed_ge;
uint8_t eb_get(uint16_t i);
void eb_set(uint16_t i, uint8_t c);

#endif
