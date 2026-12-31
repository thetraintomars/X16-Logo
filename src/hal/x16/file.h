/* file.h — what file.c (opening, reading, writing: code bank 15),
   filepos.c (positions: code bank 11) and dir.c (closing: code bank
   18) share. Bank 15 was too full
   for all of it (2026-12-20). */
#ifndef X16_FILE_H
#define X16_FILE_H

#include <stdbool.h>
#include <stdint.h>

#include "hal/hal.h"

#define FIRST_LFN 4   /* handle h is logical file and channel 4 + h */

/* where a DOS string ("@:name,S,W", "S:name", a listing's command) is
   built: the top 256 bytes of the REPL's line (core/repl.c repl_line,
   idle while a program runs), as the KERNAL reads names from low RAM
   and names are up to HAL_NAME_MAX (248) characters: too long for the C
   stack, and Logo with Forth has no resident RAM to spare for them.
   Not pbuf: writing to a file read to its end opens it again
   (filepos.c) while a word is being printed from pbuf. Each use builds
   and sends its string within one call; Forth's file words inside Logo
   use it too (forth/src/fsys.h f_namebuf). */
extern char repl_line[];
#define DOS_NAME (repl_line + 256)

/* in_use: 0 free, IN_DRIVE a file on the drive, IN_CART one in the
   cartridge */
enum { IN_DRIVE = 1, IN_CART };
extern uint8_t in_use[HAL_FILES];
extern bool at_eof[HAL_FILES];     /* the last byte has been read */
extern bool after_cr[HAL_FILES];   /* the last line ended with '\r' */
/* how writing each file went, for dir.c's hal_fclose: HAL_CUT,
   HAL_WERR (hal.h), WROTE (written to, so its close is checked) */
#define WROTE 4
extern uint8_t wrote[HAL_FILES];

/* hal_fopen opened handle h in mode: filepos.c keeps the mode, to open
   it again after the drive closed it at its end (the name from the core:
   hal.h file_path); an update file ('u') goes to its end */
void file_opened(int8_t h, char mode);

#endif
