/* console_config.h — X16 Logo's settings for x16-kit/console (its
   console_place.h says what each means): the layout's code in bank 15,
   the line editor in 20, SETSPLIT's in 14 and the resize in 25 (with
   the 640x480 set-up that calls it), the rows' colours they share in
   20; while a key is waited for, the
   moving turtles' trails (x16/system.c x16_frame); WHEN's handlers at
   the prompt; output to files and the editor (hal/con.c
   con_redirected); the editor's screen put away before the console's
   shows; the tiles redrawn; the history (core/history.c). The
   self-test has no code banks and prints through the KERNAL. Logo's
   own console parts: hal/con.c, hal/x16/console.c. */
#ifndef LOGO_CONSOLE_CONFIG_H
#define LOGO_CONSOLE_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

#if defined(HAL_X16)
#if defined(LOGO_SELFTEST)
#define CON_KERNAL_ONLY 1
#else
#define CON_LAYOUT_BANK 15      /* core/bank.h BANK_LAYOUT */
#define CON_ZP __attribute__((section(".zp.bss")))        /* stride (hal.h ZEROPAGE) */
#define CON_ZP_DATA __attribute__((section(".zp.data")))  /* ROWS */
#define CON_LINEEDIT_BANK 20    /* BANK_LINEEDIT */
#define CON_SPLIT_SECTION .bank14.text
#define CON_RESIZE_SECTION .bank25.text
#define CON_RECOLOR_BANK 20     /* the layouts' row colours (2026-12-29: out of low RAM) */
#define CON_MORE_BANK 21        /* MORE's question (2026-12-30: out of low RAM) */
#endif
void x16_frame(void);   /* hal/x16/system.c: the next VSYNC, trails drawn */
#define CON_FRAME() x16_frame()
#endif

#if !defined(LOGO_SELFTEST)
extern uint8_t con_wake;                /* hal/x16/console.c: the REPL reads */
extern volatile uint8_t ev_any;         /* services/motion.h */
bool when_poll(uint8_t how);
#define CON_PROMPT_EVENT() (con_wake && ev_any && when_poll(1 /* WHEN_PROMPT */))
extern uint8_t ed_parked;               /* x16-kit/edit */
void edit_hide(void);                   /* core/far.c */
#define CON_BEFORE_SCREEN()                                                                        \
    do {                                                                                           \
        if (ed_parked)                                                                             \
            edit_hide();                                                                           \
    } while (0)
int con_history(uint8_t back, char *buf, uint16_t max);   /* core/history.c */
#define CON_HISTORY(back, buf, max) con_history((back), (buf), (max))
#endif
bool con_redirected(char c);            /* hal/con.c */
#define CON_REDIRECT(c) con_redirected(c)
void tiles_redraw(void);                /* services/tiles.c */
#define CON_ON_LAYOUT() tiles_redraw()
#include "core/divide.h"
#define CON_UDIV16(a, b) udiv16((a), (b))
#if defined(LOGO_TEST_FILE)
#define CON_TEST_FILE 1
#define CON_TEST_NAME "TEST.LG"
#endif

#endif
