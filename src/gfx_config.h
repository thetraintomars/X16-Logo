/* gfx_config.h — X16 Logo's settings for x16-kit/gfx (its gfx_place.h
   says what each means). The banks are core/bank.h's: the lo-res line
   with the turtle's helpers (15), the XOR line where there was room (20),
   FILL's (13), and the 640x480 module (25, BANK_HIRES), which phase C can
   leave out (core/module.h). SELFTEST.PRG has no code banks: lo-res
   only, and no FILL. */
#ifndef LOGO_GFX_CONFIG_H
#define LOGO_GFX_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

#if defined(LOGO_SELFTEST)
#define GFX_NO_HIRES 1
#else
#define GFX_FILL 1
#if defined(HAL_X16)
#define GFX_LORES_BANK 15
#define GFX_XOR_BANK 20
#define GFX_FILL_BANK 13
#define GFX_HIRES_BANK 25
#endif
/* after a mode change: the console, MORE's page size and the mouse's
   range follow (x16/console.c, in bank 25; host: hal_host.c) */
void logo_gfx_mode(uint8_t m);
#define GFX_ON_MODE(m) logo_gfx_mode(m)
/* with the 640x480 module left out the screen is always 320x240:
   SETRES 640 gives its error, LORES only clears the drawing */
bool logo_gfx_allowed(uint8_t m);
#define GFX_MODE_ALLOWED(m) logo_gfx_allowed(m)
#endif

#endif
