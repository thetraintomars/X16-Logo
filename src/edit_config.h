/* edit_config.h — X16 Logo's settings for x16-kit/edit (its
   edit_place.h says what each means): the editor and its screen in code
   bank 21 (BANK_FILES2), its text in the top 5 banks of the evaluator
   stack (free while EDIT runs at the prompt or in a shallow program:
   EDIT checks), its map in the VRAM vera.h keeps for it; keys from
   Logo's console (so the test builds' input types them), files Logo's.
   EDIT's round trip through F1/F7/F8/F9 is prims/edhook.c and
   lib/LOGOLIB/LIB.EDLOOP.LG. */
#ifndef LOGO_EDIT_CONFIG_H
#define LOGO_EDIT_CONFIG_H

#include "core/memmap.h"
#include "hal/hal.h"

#if defined(HAL_X16) && !defined(LOGO_SELFTEST)
#define EDIT_BANK 21
#endif
#define EDIT_TEXT_BANK0 (STACK_BANK0 + STACK_BANKS - ED_BANKS)
#define EDIT_MAP 0x14400UL   /* x16/vera.h's map */
#define EDIT_GETKEY() con_getc()
#define EDIT_GETKEY_WAIT(t) con_getc_wait(t)
#define EDIT_TIMEOUT CON_TIMEOUT
#define EDIT_KEYP() con_keyp()
#define EDIT_WAIT(t) hal_wait_ticks(t)
#define EDIT_FGETC(h) hal_fgetc(h)
#define EDIT_FPUTC(h, c) hal_fputc((h), (c))
#define EDIT_HOST_SHOW "LOGO_EDSCREEN"

#endif
