/* gfx_config.h — X16 Forth's settings for x16-kit/gfx (its gfx_place.h
   says what each means): all of it in bank 7, with x16-kit/psg (forth.h;
   640x480 was in bank 8 until the FM words came there). */
#ifndef FORTH_GFX_CONFIG_H
#define FORTH_GFX_CONFIG_H

#define GFX_FILL 1
#if defined(__mos__)
#define GFX_LORES_BANK 7
#define GFX_XOR_BANK 7
#define GFX_FILL_BANK 7
#define GFX_HIRES_BANK 7
#endif

#endif
