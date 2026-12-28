/* song_place.h — song's settings, from the program's song_config.h (C
   and, through the C preprocessor, the .S files). Part of x16-kit (MIT
   licence; see README.md).

     SONG_BANK        the bank of the player: song.c, its task
                      (song_task.S), the pattern table and the store
                      (resident if not defined); the program's vs_tasks
                      maps it before song_task
     SONG_KIT_BANK    the bank of the drum kit and the mailbox's reader
                      (song_kit.c, song_events.S): x16-kit/psg's
                      PSGV_BANK and x16-kit/fm's FMV_BANK, as it starts
                      their notes (default: the same as SONG_BANK)
     SONG_STATE       a low-RAM address for the 80 bytes both banks and
                      the program read (song.h): sg_on +0, sg_beats +1
                      (+2-+4 spare), mb_n +5, mb[64] +6 (the mailbox),
                      sg_fade +70, kit_pool +71, kit_need[8] +72; else
                      reserved in .bss
     SONG_STORE, SONG_STORE_SIZE  the patterns' store: a symbol (Logo:
                      the rest of SONG_BANK, from its linker script) and
                      its size in bytes; else an array of SONG_STORE_SIZE
                      (default 4096) in SONG_BANK
     SONG_NAMES_BANK  the bank of song_drum, the drums' names (default
                      SONG_BANK)
     SONG_BEAT_FLAG   a byte (a symbol) the task sets to 1 at each beat,
                      for the program (Logo: WHEN [beat]'s ev_any)
     SONG_ON_START()  called as a song starts (default vs_install())
     SONG_UDIV16      the program's own 16-bit unsigned divide, (n, d)
   Read by the assembler too: only #defines (or C under
   !__ASSEMBLER__). */
#ifndef SONG_PLACE_H
#define SONG_PLACE_H

#if defined(__has_include)
#if __has_include("song_config.h")
#include "song_config.h"
#endif
#endif

#if !defined(SONG_KIT_BANK) && defined(SONG_BANK)
#define SONG_KIT_BANK SONG_BANK
#endif
#if !defined(SONG_STORE_SIZE)
#define SONG_STORE_SIZE 4096
#endif
#if !defined(SONG_ON_START)
#define SONG_ON_START() vs_install()
#endif

#define SONG_STR_(x) #x
#define SONG_STR(x) SONG_STR_(x)
#define SONG_PRAGMA_(b)                                                       \
    _Pragma(SONG_STR(clang section text = SONG_STR(.bank##b.text) rodata = SONG_STR(.bank##b.rodata)))
#define SONG_PLACE(b) SONG_PRAGMA_(b)
#define SONG_DATA_(b, n) __attribute__((section(SONG_STR(.bank##b.data.n))))
#define SONG_DATA(b, n) SONG_DATA_(b, n)

#endif
