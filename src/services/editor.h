/* editor.h — the full-screen editor (editor.c, code bank 21 on the X16).
   Everything goes through one entry, ed_op (edit_op in far.c from other
   banks): one resident wrapper instead of ten saves resident RAM. */
#ifndef EDITOR_H
#define EDITOR_H

#include <stdbool.h>
#include <stdint.h>

enum {
    ED_OP_RUN,       /* edit the text on the editor screen, p the status
                        line message (or 0): ED_QUIT, ED_SAVE, or 1, 7, 8
                        for F1, F7, F8, F9 (EDIT runs EDIT.Fn) */
    ED_OP_START,     /* cursor to the start (after filling) */
    ED_OP_ROOM,      /* buffer not nearly full */
    ED_OP_REWIND,    /* read from the start */
    ED_OP_READLINE,  /* the next line into p (n bytes), as hal_freadline;
                        a longer line is cut to fit and ED_LONG is added
                        to the length, so the caller can say so */
    ED_OP_LOAD,      /* EDITFILE: open file n's text in */
    ED_OP_SAVE,      /* EDITFILE: the text out to file n; 0: error */
    ED_OP_CURLINE,   /* the cursor's line when F1/F7/F8 left (n 1: its column) */
    ED_OP_PUTLINE,   /* one more line (p, n bytes) at the cursor */
    ED_OP_GOTO,      /* cursor to the start of line n (from 1) */
    ED_OP_SIZE,      /* the text's length in bytes (EDITFILE: room for it) */
};
#define ED_QUIT 0     /* ED_OP_RUN: F10, Esc or STOP */
#define ED_SAVE 255   /* F2 */
#define ED_LONG 0x4000   /* ED_OP_READLINE: the line didn't fit (HAL_LONG) */

int ed_op(uint8_t op, char *p, uint16_t n);
int edit_op(uint8_t op, char *p, uint16_t n);   /* far.c */

#define edit_run(m)        ((uint8_t)edit_op(ED_OP_RUN, (char *)(m), 0))
#define edit_start()       ((void)edit_op(ED_OP_START, 0, 0))
#define edit_room()        ((bool)edit_op(ED_OP_ROOM, 0, 0))
#define edit_rewind()      ((void)edit_op(ED_OP_REWIND, 0, 0))
#define edit_readline(b, m) edit_op(ED_OP_READLINE, (b), (m))
#define edit_load(h)       ((void)edit_op(ED_OP_LOAD, 0, (uint16_t)(h)))
#define edit_save(h)       ((bool)edit_op(ED_OP_SAVE, 0, (uint16_t)(h)))
#define edit_cur_line()    ((uint16_t)edit_op(ED_OP_CURLINE, 0, 0))
#define edit_cur_col()     ((uint16_t)edit_op(ED_OP_CURLINE, 0, 1))
#define edit_put_line(s, n) ((void)edit_op(ED_OP_PUTLINE, (char *)(s), (n)))
#define edit_goto_line(n)  ((void)edit_op(ED_OP_GOTO, 0, (n)))
#define edit_size()        ((uint16_t)edit_op(ED_OP_SIZE, 0, 0))

#endif
