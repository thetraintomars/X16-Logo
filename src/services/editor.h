/* editor.h — the full-screen editor: x16-kit/edit (edit.h: ED_OP_*,
   ed_op; code bank 21 on the X16). Other banks reach it through edit_op
   (far.c): one resident wrapper instead of ten saves resident RAM. */
#ifndef EDITOR_H
#define EDITOR_H

#include <stdbool.h>
#include <stdint.h>

#include "edit.h"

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
