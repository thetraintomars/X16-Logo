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
     FM_UDIV16         the program's own 16-bit unsigned divide, (n, d),
                       for fm_bg_text (else it has one of its own)
   The voices (fmv.c, fmv_lfo.c, fmv_rom.S, fmv_task.S):
     FMV_BANK          the bank of the voices' code, state and task
                       (resident if not defined): the program's vs_tasks
                       maps it before fmv_task. Their ROM calls share
                       FM_ZP_SAVE with fm_rom.S (the two never nest)
     FMV_FADE          a byte (a symbol: the program's variable) added to
                       the attenuation of every note fmv_ev_note starts,
                       a sequencer's (Logo: its song's FADE); default
                       fmv_fade, the module's own
     FMV_ON_START()    called as each note starts (default vs_install())
     FMV_CLAIM(ch)     called before the program changes channel ch's
                       instrument, volume or pan, or plays on it: a hook
                       for a program that lends channels to its own
                       task (Logo's drum kit) to take one back
     FMV_NO_LFO        leave fmv_lfo out
     FM_CHECKSUM       add each note's key code and fraction, and the
                       LFO's registers, to x16-kit/psg's snd_checksum
                       (with PSG_CHECKSUM; for golden tests)
   Read by the assembler too: only #defines (or C under
   !__ASSEMBLER__). */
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

#if !defined(FMV_FADE)
#define FMV_FADE fmv_fade
#define FMV_FADE_OWN 1
#endif
#if !defined(FMV_ON_START)
#define FMV_ON_START() vs_install()
#endif
#if !defined(FMV_CLAIM)
#define FMV_CLAIM(ch) ((void)0)
#endif

#define FM_STR_(x) #x
#define FM_STR(x) FM_STR_(x)
#define FM_PRAGMA_(b)                                                         \
    _Pragma(FM_STR(clang section text = FM_STR(.bank##b.text) rodata = FM_STR(.bank##b.rodata)))
#define FM_PLACE(b) FM_PRAGMA_(b)
/* a data section in bank b, for the voices' state */
#define FM_DATA_(b) __attribute__((section(FM_STR(.bank##b.data.fmv))))
#define FM_DATA(b) FM_DATA_(b)

#endif
