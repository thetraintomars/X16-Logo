/* write.h — what both edit's host test (test/test_edit.c) and its X16
   example (example/write.c) do and print: a text put in, edited by a
   script of keys (moving, typing, a cut and a paste, a find, a function
   key's message, F2), then read back with the cursor's place, and the
   editor's screen rows as the X16 shows them (read back from VERA) or
   the PC keeps them. Part of x16-kit (MIT licence; see ../README.md). */
#ifndef EDIT_WRITE_H
#define EDIT_WRITE_H

#include <stdio.h>
#include <string.h>

#include "edit.h"

/* screen row y as shown (the program's: VERA's map, or the PC's cells) */
static void screen_row(uint8_t y, char *out);

/* the keys: X16 codes */
static const unsigned char edit1[] = {
    0x11, 0x04, '!', '!',  /* Down, End: "beta!!" */
    0x16, 'x', 0x14,       /* F11 (no use: a message), x, Backspace */
    0x13, 0x86,            /* Home, F3: "beta!!" cut, onto "gamma" */
    0x11, 0x87,            /* Down (the empty last line), F5: pasted */
    0x8B, 'A', 'L', 0x0D, 0x1B, /* F6 find "al" (either case), Esc */
    '>',                   /* typed at the match */
    0x89,                  /* F2: save */
};
/* then a function key leaves for the program's turn: Down Down End F8 */
static const unsigned char edit2[] = {0x11, 0x11, 0x04, 0x8C};
static const unsigned char *keys;
static uint8_t nkeys, next;
int script_key(void) { return next < nkeys ? keys[next++] : -1; }

static int run(const unsigned char *k, uint8_t n)
{
    keys = k;
    nkeys = n;
    next = 0;
    return ed_op(ED_OP_RUN, 0, 0);
}

static void write(void)
{
    static const char *lines[] = {"alpha", "beta", "gamma"};
    edbuf_open();
    for (uint8_t i = 0; i < 3; i++)
        ed_op(ED_OP_PUTLINE, (char *)lines[i], (uint16_t)strlen(lines[i]));
    ed_op(ED_OP_START, 0, 0);
    int r = run(edit1, sizeof edit1);
    printf("result %d, size %d\n", r, ed_op(ED_OP_SIZE, 0, 0));
    char buf[90];
    ed_op(ED_OP_REWIND, 0, 0);
    int n;
    while ((n = ed_op(ED_OP_READLINE, buf, sizeof buf)) >= 0)
        printf("[%s] %d\n", buf, n);
    for (uint8_t y = 0; y < 5; y++) {
        screen_row(y, buf);
        printf("row %u |%s|\n", y, buf);
    }
    screen_row(ED_ROWS - 1, buf);
    printf("status |%s|\n", buf);
    ed_op(ED_OP_START, 0, 0);
    r = run(edit2, sizeof edit2);
    printf("F8: %d, line %d column %d, up %u parked %u\n", r, ed_op(ED_OP_CURLINE, 0, 0),
           ed_op(ED_OP_CURLINE, 0, 1), ed_up, ed_parked);
    screen_row(ED_ROWS - 1, buf);
    printf("status |%s|\n", buf);
    ed_screen(false);
    printf("up %u\n", ed_up);
}

#endif
