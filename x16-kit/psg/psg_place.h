/* psg_place.h — psg's settings, from the program's psg_config.h (C and,
   through the C preprocessor, psg_task.S). Part of x16-kit (MIT licence;
   see README.md).

     PSG_BANK          the bank of psg.c (tones, the queue's C side);
                       resident if not defined (x16-kit/banks)
     PSG_TASK_SECTION  where psg_task.S goes (default resident): with
                       the program's vs_tasks, which calls snd_task
     PSG_QUEUE         a low-RAM address for the queue's 85 bytes (else
                       reserved in .bss): 16 notes as five byte arrays
                       (frequency lo, hi; volume register; ticks lo, hi),
                       then head, tail, ticks left (2), busy
     SND_BG_VOICE      the PSG voice the queue plays on (default 15)
     SND_VOLUME        the queue's volume (default 63)
     PSG_CHECKSUM      keep snd_checksum, a sum of every PSG register
                       byte written (for golden tests; X16: read back from
                       VRAM, so a write that went astray shows)
   The voices (psg_voices.c, psg_vtask.S):
     PSGV_BANK         the bank of the voices' C side, their state and
                       their task (resident if not defined): the
                       program's vs_tasks maps it before psgv_task
     PSGV_FADE         a byte (a symbol: the program's variable) taken
                       off the level of every note started by
                       psgv_ev_note, a sequencer's (Logo: its song's
                       FADE); default psgv_fade, the module's own
     PSGV_ON_START()   called as each note starts (default
                       vs_install(), which starts the dispatcher once)
     PSGV_SUM_REGS     with PSG_CHECKSUM: snd_sum_regs as the voices'
                       bank reaches it (default snd_sum_regs: the same
                       bank, or resident; else a FAR wrapper)
   Read by the assembler too: only #defines (or C under
   !__ASSEMBLER__). */
#ifndef PSG_PLACE_H
#define PSG_PLACE_H

#if defined(__has_include)
#if __has_include("psg_config.h")
#include "psg_config.h"
#endif
#endif

#if !defined(SND_BG_VOICE)
#define SND_BG_VOICE 15
#endif
#if !defined(SND_VOLUME)
#define SND_VOLUME 63
#endif

#if !defined(PSGV_FADE)
#define PSGV_FADE psgv_fade
#define PSGV_FADE_OWN 1
#endif
#if !defined(PSGV_ON_START)
#define PSGV_ON_START() vs_install()
#endif
#if !defined(PSGV_SUM_REGS)
#define PSGV_SUM_REGS snd_sum_regs
#endif

#define PSG_STR_(x) #x
#define PSG_STR(x) PSG_STR_(x)
#define PSG_PRAGMA_(b)                                                        \
    _Pragma(PSG_STR(clang section text = PSG_STR(.bank##b.text) rodata = PSG_STR(.bank##b.rodata)))
#define PSG_PLACE(b) PSG_PRAGMA_(b)
/* a data section in bank b, for the voices' state */
#define PSG_DATA_(b) __attribute__((section(PSG_STR(.bank##b.data.psgv))))
#define PSG_DATA(b) PSG_DATA_(b)

#endif
