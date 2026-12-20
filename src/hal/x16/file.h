/* file.h — what file.c (opening, reading, writing: code bank 15) and
   filepos.c (positions: code bank 21) share. Bank 15 was too full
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

/* hal_fopen opened handle h as name in mode: filepos.c keeps them, to
   open it again after the drive closed it at its end; an update file
   ('u') goes to its end */
void file_opened(int8_t h, const char *name, char mode);

#endif
