/* edit_place.h — edit's settings and hooks, from the program's
   edit_config.h (all optional). Part of x16-kit (MIT licence; see
   README.md).

   Where things go:
     EDIT_BANK           the code bank of edit.c and edit_screen.c (they
                         call each other): resident if not defined
     EDIT_TEXT_BANK0     the first of the 5 RAM banks the text (4) and
                         the clipboard (1) borrow while editing (X16; an
                         expression is fine, read at edbuf_open). Default
                         59: the top of 512 KB
     EDIT_MAP            VRAM for the editor's own 128 x 64 text map (16
                         KB, 512-byte aligned); default $14400
   Hooks (default in brackets):
     EDIT_GETKEY()       the next key, X16 codes; < 0 at the end of the
                         input (quits) [the KERNAL's GETIN, waiting]
     EDIT_GETKEY_WAIT(t) the same, but EDIT_TIMEOUT after t 60ths of a
                         second without one [GETIN and the KERNAL clock]
     EDIT_TIMEOUT        [-2]
     EDIT_KEYP()         is a key waiting? [the KERNAL's buffer]
     EDIT_WAIT(t)        t 60ths of a second [the KERNAL clock]
     EDIT_FGETC(h)       a byte of open file h, < 0 at its end
     EDIT_FPUTC(h, c)    a byte to it; false if writing failed
                         (no default: ED_OP_LOAD and ED_OP_SAVE need them)
     EDIT_ON_SCREEN(on)  just before the editor's screen comes up (on)
                         and just after it goes (a program with something
                         of its own at EDIT_MAP keeps it elsewhere)
     EDIT_KEYS           the status line's key list (a string)
   Read by C only. */
#ifndef EDIT_PLACE_H
#define EDIT_PLACE_H

#if defined(__has_include)
#if __has_include("edit_config.h")
#include "edit_config.h"
#endif
#endif

#if !defined(EDIT_TEXT_BANK0)
#define EDIT_TEXT_BANK0 59
#endif
#if !defined(EDIT_MAP)
#define EDIT_MAP 0x14400UL
#endif
#if !defined(EDIT_TIMEOUT)
#define EDIT_TIMEOUT (-2)
#endif
#if !defined(EDIT_ON_SCREEN)
#define EDIT_ON_SCREEN(on) ((void)(on))
#endif
#if !defined(EDIT_KEYS)
#define EDIT_KEYS " F2 Save F3 Cut F4 Copy F5 Paste F6 Find F7 Format F8 Load F9 Save as F10 Quit"
#endif

#define EDIT_STR_(x) #x
#define EDIT_STR(x) EDIT_STR_(x)
#define EDIT_PRAGMA_(b)                                                                            \
    _Pragma(EDIT_STR(clang section text = EDIT_STR(.bank##b.text) rodata = EDIT_STR(.bank##b.rodata)))
#define EDIT_PLACE(b) EDIT_PRAGMA_(b)

#endif
