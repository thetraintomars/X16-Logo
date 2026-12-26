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

/* hal_fopen opened handle h as name in mode: filepos.c keeps them, to
   open it again after the drive closed it at its end; an update file
   ('u') goes to its end */
void file_opened(int8_t h, const char *name, char mode);

#endif
