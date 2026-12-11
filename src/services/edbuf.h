/* edbuf.h — the editor's text in banked RAM (edbuf.c). */
#ifndef EDBUF_H
#define EDBUF_H

#include <stdint.h>

#define ED_BANKS 5                        /* the top banks of the stack */
#define ED_SIZE  ((uint16_t)(4 * 8192u - 1))  /* bytes of text: 4 banks */
#define ED_CLIP  ((uint16_t)(4 * 8192u))      /* the clipboard: the 5th */
#define ED_CLIP_SIZE 8192u                    /* bytes of clipboard */

extern uint16_t ed_gs, ed_ge;   /* gap start (the cursor), gap end */

void    edbuf_open(void);       /* an empty text, cursor at the start */
uint8_t eb_get(uint16_t i);     /* raw byte i of the buffer */
void    eb_set(uint16_t i, uint8_t c);
void    ed_putc(char c);        /* insert at the cursor */

#endif
