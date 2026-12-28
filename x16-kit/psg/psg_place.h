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
                       VRAM, so a write that went astray shows) */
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

#define PSG_STR_(x) #x
#define PSG_STR(x) PSG_STR_(x)
#define PSG_PRAGMA_(b)                                                        \
    _Pragma(PSG_STR(clang section text = PSG_STR(.bank##b.text) rodata = PSG_STR(.bank##b.rodata)))
#define PSG_PLACE(b) PSG_PRAGMA_(b)

#endif
