/* memmap.h — how X16 Logo divides banked RAM. Same layout on the host. */
#ifndef MEMMAP_H
#define MEMMAP_H

/* golden RAM $0400-$07FF (low RAM the KERNAL leaves free):
   $0400-$0454  background sound queue (src/hal/x16/sndirq.s)
   $0455-$045A  the 60 Hz dispatcher: the KERNAL's vector, VERA state
                saved for tasks (vsync.s)
   $045B        mod_out: the modules left out (core/module.h)
   $0460-$046A  registers saved around ROM audio calls (fm.s)
   $0470-$047B  the mouse as the dispatcher last saw it (x16-kit/input:
                INPUT_STATE in src/input_config.h)
   $047C        vs_on: the dispatcher is installed (vsync.s)
   $047D-$0490  turtle motion and WHEN: flags, the task's temporaries,
                the mouse's press count (x16/motion.s; services/motion.h)
   $0494-$049F  pushbuf: up to 6 entries for stack_pushv (stack.h)
   $04A0-$04E6  songs (2026-12-23): sg_on, sg_beats, and the notes the
                song player (x16-kit/song's song_task, bank 23) hands to
                its song_events (bank 22): mb_n, then mb[16][4]; sg_fade
                (SONG_STATE in src/song_config.h)
   $04E7-$04EF  the drum kit (2026-12-23): kit_pool, kit_need[8] (x16-kit/song)
   $04F0        fm_chosen: INSTRUMENT has chosen PLAY's instrument (hal.h)
   $0500-$05FF  txt_a, $0600-$06FF txt_b: the word primitives' text
                buffers (prims.h), moved here from resident RAM
   $0500-$06FF  also PLAY's note string (FM_TEXT_MAX + 256 = 511 bytes;
                the ROM player wants it in low RAM). PLAY never runs
                while a word primitive is using txt_a/txt_b.
   $0700-$07FF  pbuf: the printer's word buffer (print.c), also the text
                of a numeric word being read as a number (number.c). Not free
                while a file is written: writing to a file read to its end
                opens it again (x16/filepos.c), in the middle of printing */
#define GOLDEN_SOUND 0x0400
#define TXT_A        0x0500
#define TXT_B        0x0600
#define FM_TEXT      0x0500
#define PBUF         0x0700
#define PUSHBUF      0x0494

/* bank 0: KERNAL */
#define CODE_BANK0     1    /* code banks 1-25 (see bank.h), from LOGO.BNK */
#define CODE_BANKS_MAX 25   /* 17 since Step 9 (motion, WHEN): +16 KB; 18 for
                               SORT, 19 for CASCADE, 20 for the line editor
                               (2026-12-18), 21 for file positions
                               (2026-12-20), 22 for the sound engine
                               (2026-12-23), 23 for songs (2026-12-23),
                               24 to make room in the sound engine's
                               bank 22 (2026-12-23): on a 512 KB X16
                               the heap now has 31 banks, not 32 (it
                               ends at bank 63, the last); 25 for the
                               640x480 module (2026-12-26, phase C: the
                               modules need banks of their own): 30
                               heap banks on 512 KB with every module
                               loaded, 31 without 640x480 */
#if defined(LOGO_FORTH)
#include "forth/logo_forth_banks.h"   /* Forth's core in 26-41 (make LOGO_FORTH=1) */
#define STACK_BANK0    FORTH_END_BANK                  /* 42 */
#else
#define STACK_BANK0    (CODE_BANK0 + CODE_BANKS_MAX)   /* 26 */
#endif
#define STACK_BANKS    8    /* evaluator stack: up to 32512 entries      */
#define HEAP_BANK0     (STACK_BANK0 + STACK_BANKS)     /* 34 */
#define HEAP_BANKS_MAX 32   /* 32 x 1024 nodes = 32768 handles (15 bits) */
#define HEAP_BANKS_MIN 8
#define MIN_BANKS      (HEAP_BANK0 + HEAP_BANKS_MIN)   /* 42 = 336 KB (every X16 has 512 KB) */

#endif
