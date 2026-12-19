/* editor.h — the full-screen editor (editor.c, code bank 11 on the X16:
   call from there or through the far.c wrappers). */
#ifndef EDITOR_H
#define EDITOR_H

#include <stdbool.h>
#include <stdint.h>

/* Edit the text in the buffer (edbuf.c) on the editor screen, with msg
   (or the keys) on the status line; true for F2 (save), false for F10,
   Esc or STOP (quit, throwing the changes away). */
bool ed_run(const char *msg);
void ed_start(void);                          /* cursor to the start */
bool ed_room(void);                           /* buffer not nearly full */
void ed_rewind(void);                         /* read from the start */
int  ed_readline(char *buf, uint16_t max);    /* like hal_freadline */
void ed_load(int8_t h);   /* EDITFILE: the open file's text in */
bool ed_save(int8_t h);   /* EDITFILE: the text out; false: error */

#endif
