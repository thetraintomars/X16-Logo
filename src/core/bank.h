/*
 * bank.h — code banking on the X16.
 *
 * Most of the interpreter runs from banked RAM ($A000-$BFFF). Linker
 * section .bankN is loaded (from LOGO.BNK) into RAM bank N at startup.
 *
 * Rules that make this work:
 *  1. Banked code may call any resident function directly.
 *  2. Resident code calls into a bank only through a FAR wrapper
 *     (src/core/far.c), which selects the bank and restores it afterwards.
 *  3. Every resident routine that switches banks to reach data (heap,
 *     stack) puts the previous bank back before returning, so the
 *     banked caller's code is mapped in again when control returns.
 *  4. Code in one bank never calls code in another bank directly.
 *  6. An error handler in banked code that cleans up and passes the
 *     error on restores err_jmp and err_bank and calls err_rejump
 *     (error.c), which maps the outer handler's bank first: a plain
 *     longjmp would run the outer handler with this bank mapped.
 *  5. A function pointer handed to resident code that may switch banks
 *     (print_obj's output function, for one) must point to resident
 *     code: the callee's bank is mapped when it is called, not the
 *     caller's. x16-kit/banks/check_banks.py can't see these calls.
 *
 * A banked source file starts with
 *     #if defined(HAL_X16)
 *     #pragma clang section text = ".bankN.text" rodata = ".bankN.rodata"
 *     #endif
 * Its functions and constants go to bank N; its variables stay in
 * resident RAM. On the host build all of this compiles away.
 */
#ifndef BANK_H
#define BANK_H

#include <stdint.h>

#include "hal/hal.h"

#define BANK_FRONT 1    /* reader, parser               */
#define BANK_ARITH 2    /* arithmetic primitives        */
#define BANK_PRIMS 3    /* data, logic, I/O primitives  */
#define BANK_TURTLE 4   /* turtle engine and primitives */
#define BANK_SPRITES 5  /* data: turtle sprite images (TURTLES.BIN) */
#define BANK_DATA2 6    /* arrays, mutators, PRINT formatting */
#define BANK_REPL 7     /* REPL, reading lines, .LOAD (the editor: BANK_FILES2;
                           streams: BANK_MATHS) */
#define BANK_LOOPS 8    /* FOR FOREACH WHILE ..., APPLY templates */
#define BANK_CONTROL 9  /* CATCH THROW, unwinding; numbers to/from text */
#define BANK_DEFINE 15  /* defining procedures (core/procdef.c; bank 9 until
                           2026-12-27) */
#define BANK_MATHS 10   /* SIN COS ARCTAN EXP LN POWER (floats); streams */
#define BANK_TEST 10    /* TEST, IFTRUE/IFFALSE's check (prims/control.c) */
#define BANK_SOUND 11   /* TONE BGTONE PLAY WAIT, the sound HAL */
#define BANK_VSYNC 11   /* the 60 Hz dispatcher and its tasks (x16/vsync.s) */
#define BANK_WORKSPACE 12 /* PO ERASE TEXT DEFINE ..., SAVE (prims/listing.c) */
#define BANK_GRAPHICS2 13 /* Step 8: FILL, LABEL */
#define BANK_SETUP 13   /* start-up after the banks load (core/setup.c) */
#define BANK_NAMES 19   /* the primitives' names and input limits (prims/names.c) */
#define BANK_TURTLES 14 /* several turtles: TELL WHO (8c), their state; shapes,
                           colours, the modes, LINE PIXEL, the bitwise operations,
                           CLOSEALL DRIBBLE ROOM (prims/closing.c): to regroup */
#define BANK_HIRES 25   /* the 640x480 mode (x16-kit/gfx's gfx_hires.c, by
                           src/gfx_config.h; console.c logo_gfx_mode
                           and con_resize): a module (phase C,
                           2026-12-26); */
#define BANK_LAYOUT 15  /* the text layout: TEXTSCREEN SPLITSCREEN FULLSCREEN
                           (x16/console.c screen_set_b) */
#define BANK_MODSTUB 15 /* table entries for primitives in banks over 15: the modules, SETPREFIX, PREFIX (core/modstub.c) */
#define BANK_INPUT 15   /* the mouse and joysticks (prims/input.c, x16/input.c) */
#define BANK_FILES 15   /* the X16 file HAL and the cartridge library (x16/file.c) */
#define BANK_MOTION 16  /* Step 9: turtles that move by themselves (services/motion.c) */
#define BANK_LINES 17   /* the turtle's clipped and wrapped lines, FILLED's outline,
                           motion trails (services/lines.c) */
#define BANK_WHEN 17    /* Step 9: WHEN handlers, events (services/when.c) */
#define BANK_DIR 18     /* directory listings (x16/dir.c): from bank 7 to 17 in Step
                           9d, to 8 in 9f (17 filled with game primitives), to 1
                           for SORT (bank 8 full), to 18 when the parser grew
                           (bank 1 full in the test build) */
#define BANK_SORT 18    /* SORT (prims/sort.c), MAP FILTER ... (prims/hof.c),
                           conditions as lists (prims/cond.c) */
#define BANK_MODULES 24 /* leaving modules out: LOGO.CFG, LOADMODULE ... (core/
                           module.c; phase C, 2026-12-26), beside the drums */
#define BANK_DRUMS 24   /* the drum kit's names (prims/drums.c, 2026-12-23) */
#define BANK_FNAME 24   /* long file names as strings (core/fname.c, 2026-12-31) */
#define BANK_CASCADE 15 /* CASCADE (prims/cascade.c): bank 18 had no room; from 19 to 22 (2026-12-23) for the primitives' names, to 24 (2026-12-23) for the sound engine, to 15 (2026-12-26) to leave 24 to the sound module */
#define BANK_EVALSLOW 19 /* evaluator's rare paths (core/evalslow.c) */
#define BANK_EXTRA 20   /* (2026-12-18) the X16 line editor (x16/console.c
                           con_readline: out of bank 7 for ERRACT), the
                           printer (core/print.c), FULLTEXT ARITY (prims/
                           procinfo.c); primitives here need resident
                           wrappers (far.c), as the table can't name it */
#define BANK_REDEF 9    /* which primitives may be redefined (prims/redef.c;
                           bank 20 until 2026-12-27) */
#define BANK_PREFIX 20  /* SETPREFIX PREFIX (core/prefix.c; bank 7 until
                            2026-12-27, when the test build's bank 7 was full;
                            table entries in BANK_MODSTUB) */
#define BANK_WRITEERR 9 /* write errors (core/writeerr.c; bank 20 until
                           2026-12-27) */
#define BANK_LINEEDIT BANK_EXTRA
#define BANK_FILES2 21  /* (2026-12-20) the full-screen editor (editor.c,
                           x16/edscreen.c) and the start-up variables;
                           file positions were here, now in BANK_SOUND */
#define BANK_VOICES 22  /* (2026-12-23) the sound engine's voices: NOTE,
                           SETENVELOPE ... (prims/voices.c), their state
                           and the 60 Hz tasks (x16-kit/psg's and fm's
                           voices: src/psg_config.h, src/fm_config.h;
                           Logo's songs' notes and drum kit, x16/voices.c,
                           voiceirq.s) */
#define BANK_SONG 23    /* (2026-12-23) songs: PATTERN PLAYSONG ... (prims/
                           song.c, through far.c song_op), the patterns and
                           the 60 Hz player (x16-kit/song); the rest of
                           the bank after the code holds the patterns */
#define BANK_MORE 1     /* big angles (prims/angle.c, 2026-12-26: bank 4
                           was full); in 24 until the sound module took
                           it, then 15 until module.c needed the room */
#define BANK_TILES 16   /* tiles (services/tiles.c), with the turtles that
                           move by themselves: the games module (phase C,
                           2026-12-26); its primitives' entries are in
                           BANK_WHEN (when.c), through far.c tiles_op */
#if defined(LOGO_FORTH)
#define CODE_BANKS 32   /* with Forth's core (make LOGO_FORTH=1): its code in 26-32 (src/forth) */
#else
#define CODE_BANKS 25   /* banks 1..CODE_BANKS come from LOGO.BNK */
#endif
/* Not a bank: in prims.def's table, a primitive run once per told
   turtle (TRT), from BANK_TURTLE; prim_call does that (far.c). Bank 0
   is the KERNAL's, so no primitive's function is there: in the table
   only the control primitives (CTRL) have it, and the evaluator runs
   those itself, never through prim_call. */
#define BANK_TURTLE_EACH 0
/* Not a bank either: a per-turtle primitive whose function is in
   BANK_MOTION (MOT in prims.def; services/motion.c). The table's bank
   field has 4 bits; bank 5 holds data (the sprite images, then the
   motion table), never a primitive's function, so 5 is free to mean
   this. */
#define BANK_MOTION_EACH BANK_SPRITES
/* Not a bank either: a primitive whose function is in BANK_WHEN (17),
   which the table's 4 bits can't hold (W17 in prims.def). No primitive
   is in bank 1 (the reader and parser), so 1 is free to mean this. */
#define BANK_PRIM_17 BANK_FRONT
/* Not a bank either: a primitive whose function is in BANK_VOICES (22),
   too big for the 4 bits (VOI in prims.def). Bank 9 holds no primitive
   (unwinding, defining, numbers as text), so 9 is free to mean this. */
#define BANK_PRIM_22 BANK_CONTROL

/* FAR(bank, expr) and FARV(bank, stmt) (the wrappers' bank switch),
   BANKED_ENTRY (entry points called through them must not be inlined
   into their resident wrapper, and the wrappers themselves stay out of
   line, or LTO may copy a wrapper's direct call into a bank into its
   resident caller) and BSTR("text") (a string constant in the calling
   file's code bank, for strings read while that bank is mapped: passed
   straight to err_str, err_simple, con_puts and the like, never kept
   and read later from another bank) come from x16-kit/banks. Logo
   switches banks through the HAL. On the host they compile away. */
#define BANK_GET() mem_bank_get()
#define BANK_SET(b) mem_bank_set(b)
#include "../../x16-kit/banks/banks.h"

#endif
