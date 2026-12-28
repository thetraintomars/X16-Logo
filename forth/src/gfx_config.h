/* gfx_config.h — X16 Forth's settings for x16-kit/gfx (its gfx_place.h
   says what each means): 320x240, its XOR lines and the fill helpers in
   bank 7, all of 640x480 and the mode set-up in bank 8 (forth.h). */
#ifndef FORTH_GFX_CONFIG_H
#define FORTH_GFX_CONFIG_H

#define GFX_FILL 1
#if defined(__mos__)
#define GFX_LORES_BANK 7
#define GFX_XOR_BANK 7
#define GFX_FILL_BANK 7
#define GFX_HIRES_BANK 8
#endif

#endif
