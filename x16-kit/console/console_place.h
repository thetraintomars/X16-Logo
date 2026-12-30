/* console_place.h — console's settings and hooks, from the program's
   console_config.h (all optional). Part of x16-kit (MIT licence; see
   README.md).

   Where the code goes (the rest is resident: output and keys are used
   from everywhere):
     CON_LAYOUT_BANK     screen_set's work (layouts change rarely); the
                         resident screen_set reaches it (x16-kit/banks)
     CON_LINEEDIT_BANK   con_readline's line editor; the resident
                         con_readline reaches it
     CON_RESIZE_SECTION, CON_SPLIT_SECTION  section names for con_resize
                         and screen_split_rows (rare: a mode change,
                         SETSPLIT); resident if not given
     CON_RECOLOR_BANK    the rows' colours set again, which those three
                         share (about 220 bytes); its callers reach it
                         through a resident stub; resident if not given
     CON_MORE_BANK       MORE's question when a page is full ("-- more
                         --", once a screenful); resident if not given
   Hooks (default in brackets):
     CON_FRAME()         while a key is waited for, once a frame [wait for
                         the KERNAL clock to tick]: X16 Logo and Forth
                         draw moving turtles' trails here
     CON_PROMPT_EVENT()  true: con_readline gives up with CON_EVENT, the
                         line so far kept (con_resume) [0]: Logo's WHEN
     CON_REDIRECT(c)     true: c went somewhere else (a file, the
                         editor), not the screen [0]
     CON_BEFORE_SCREEN() before the console draws or reads a key [nothing]:
                         Logo brings its screen back from the editor
     CON_ON_LAYOUT()     after SPLITSCREEN shows the graphics again
                         [nothing]: Logo redraws its tiles
     CON_HISTORY(back, buf, max)  the line typed `back` lines ago into buf,
                         its length or -1 [-1: no history]
     CON_GETIN()         a key, 0 if none [the KERNAL's GETIN]
     CON_KEYP()          a key waiting? [the KERNAL's keyboard queue]
     CON_UDIV16(a, b)    the program's 16-bit division [a / b]
     CON_KERNAL_ONLY     con_putc prints through the KERNAL only (a program
                         with no console of its own: X16 Logo's self-test)
     CON_TEST_FILE       a test build: keys and lines come from the file
                         CON_TEST_NAME (default "TEST.IN") opened as file
                         CON_TEST_IN (2), and output goes to the KERNAL
                         too, through file CON_TEST_OUT (3), so x16emu
                         -echo shows it
   Read by C only. */
#ifndef CONSOLE_PLACE_H
#define CONSOLE_PLACE_H

#if defined(__has_include)
#if __has_include("console_config.h")
#include "console_config.h"
#endif
#endif

/* CON_ZP, CON_ZP_DATA: placed before the busiest variables (the map
   row's stride; the rows, which starts at 30), e.g. zero page sections
   (.zp.bss, .zp.data), so they stay there whatever else a program puts
   in zero page; nothing if not given */
#if !defined(CON_ZP)
#define CON_ZP
#endif
#if !defined(CON_ZP_DATA)
#define CON_ZP_DATA
#endif
#if !defined(CON_PROMPT_EVENT)
#define CON_PROMPT_EVENT() 0
#endif
#if !defined(CON_REDIRECT)
#define CON_REDIRECT(c) ((void)(c), 0)
#endif
#if !defined(CON_BEFORE_SCREEN)
#define CON_BEFORE_SCREEN() ((void)0)
#endif
#if !defined(CON_ON_LAYOUT)
#define CON_ON_LAYOUT() ((void)0)
#endif
#if !defined(CON_HISTORY)
#define CON_HISTORY(back, buf, max) ((void)(back), (void)(buf), (void)(max), -1)
#endif
#if !defined(CON_UDIV16)
#define CON_UDIV16(a, b) ((uint16_t)((a) / (b)))
#endif
#if !defined(CON_TEST_NAME)
#define CON_TEST_NAME "TEST.IN"
#endif
#if !defined(CON_TEST_IN)
#define CON_TEST_IN 2
#endif
#if !defined(CON_TEST_OUT)
#define CON_TEST_OUT 3
#endif
#if defined(__mos__)
#if !defined(CON_GETIN)
#define CON_GETIN() cbm_k_getin()
#endif
#if !defined(CON_KEYP)
#define CON_KEYP() (cx16_k_kbdbuf_peek(0) >= 0)
#endif
#endif

#endif
