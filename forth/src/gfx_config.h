/* gfx_config.h — X16 Forth's settings for x16-kit/gfx (its gfx_place.h
   says what each means): in bank 6 with the graphics words (sys6.c),
   but 640x480 in bank 13 (forth.h HIRES_BANK: bank 6 had no room once
   FILL came), and the fill side (its helpers, the flood, LABEL's text,
   FILLED's polygons) in bank 15 (GFX2_BANK, 2026-12-29), reached through
   main.c's stubs. */
#ifndef FORTH_GFX_CONFIG_H
#define FORTH_GFX_CONFIG_H

#define GFX_FILL 1
#if defined(__mos__)
#define GFX_LORES_BANK 6
#define GFX_XOR_BANK 6
#define GFX_FILL_BANK 15 /* forth.h GFX2_BANK: the flood, text, polygons */
#define GFX_HIRES_BANK 13
#endif

#endif
