/* fm_place.h — fm's settings, from the program's fm_config.h (C and,
   through the C preprocessor, the .S files). Part of x16-kit (MIT
   licence; see README.md).

     FM_BANK           the bank of fm.c, fm_rom.S and the queue's data
                       (resident if not defined); the queue's task reads
                       its data with this bank mapped, so the program's
                       vs_tasks maps it before calling fm_task
     FM_TASK_SECTION   where fm_task.S goes (default: with FM_BANK, or
                       resident)
     FM_ZP_SAVE        a low-RAM address for the 11 bytes saved around
                       ROM calls (llvm-mos's rc20-rc29, which the ROM's
                       audio routines use as r0-r15; and the ROM bank)
     FM_TEXT           a low-RAM address for PLAY's note string,
                       FM_TEXT_MAX + 256 bytes (the ROM's player wants it
                       in low RAM); else reserved in .bss
     FM_BG_CHANNEL     the YM2151 channel the queue plays on (default 7)
   Read by the assembler too: only #defines. */
#ifndef FM_PLACE_H
#define FM_PLACE_H

#if defined(__has_include)
#if __has_include("fm_config.h")
#include "fm_config.h"
#endif
#endif

#if !defined(FM_BG_CHANNEL)
#define FM_BG_CHANNEL 7
#endif
#define FM_BG_QUEUE 128 /* entries (one is always left free) */
#define FM_TEXT_MAX 255

#define FM_STR_(x) #x
#define FM_STR(x) FM_STR_(x)
#define FM_PRAGMA_(b)                                                         \
    _Pragma(FM_STR(clang section text = FM_STR(.bank##b.text) rodata = FM_STR(.bank##b.rodata)))
#define FM_PLACE(b) FM_PRAGMA_(b)

#endif
