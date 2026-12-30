/* logo_forth_banks.h — where Forth's core goes inside X16 Logo (phase 4,
   step 3c, 2026-12-29: a first layout, to measure; built only with
   make LOGO_FORTH=1). forth/src/forth.h reads it when FORTH_IN_LOGO is
   defined, in place of FORTH.PRG's numbers; logo_forth_banks.inc is the
   same for the assembly. Logo's own code is banks 1-25; Forth's core
   code follows in LOGO.BNK (26-32: Logo's CODE_BANKS, core/bank.h),
   then its banks made at run time, then Logo's evaluator stack and heap
   (core/memmap.h STACK_BANK0 is FORTH_END_BANK). */
#ifndef LOGO_FORTH_BANKS_H
#define LOGO_FORTH_BANKS_H

#define SYS_BANK 26     /* the interpreter and compiler (forth/src/sys.c) */
#define SYS2_BANK 27    /* start-up, number printing, error messages */
#define SYS3_BANK 28    /* the words written in C that don't compile */
#define SYS4_BANK 29    /* the compiling words that define or parse */
#define SYS5_BANK 30    /* the File Access word set */
#define SYS18_BANK 31   /* the headers' routines (hdr18.c) */
#define FAR_BANK 31     /* and far memory's words (far17.c) */
#define DICT0 32        /* the kernel (from LOGO.BNK), then the code banks */
#define NDICT 4         /* code banks DICT0 .. DICT0+3, made at start-up */
#define DATA_BANK 36    /* data space: 36-38 */
#define HDR_BANK 39     /* the headers: fields, names, hash */
#define NAME_BANK 40
#define HASH_BANK 41
#define FORTH_END_BANK 42 /* the first bank after Forth's */
#define FIXED_BANKS 255 /* no banks from Forth's allocator yet (far memory, -8) */
#define NBANKS 0        /* (FORTH.PRG's FORTH.BNK; Logo loads the banks) */
#define FAST_SIZE 2u    /* FAST's area: none for now inside Logo (Tim, 2026-12-29: the narrowed scope; FAST then has no room, -8) */
#define X16_TABLE_BANK SYS_BANK /* no X16 words yet: src/forth/lforth.c */

#endif
