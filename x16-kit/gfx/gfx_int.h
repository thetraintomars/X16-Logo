/* gfx_int.h — what gfx's own files call in each other (not the API:
   gfx.h). Part of x16-kit (MIT licence; see README.md). Each of these is
   in the bank of its file's part (gfx_place.h); gfx.c's resident entry
   points map it first. */
#ifndef GFX_INT_H
#define GFX_INT_H

#include <stdbool.h>
#include <stdint.h>

#include "gfx_place.h"

/* gfx_lores.c (GFX_LORES_BANK) */
GFX_ENTRY void gfx_lo_plot(int16_t x, int16_t y, uint8_t c);
GFX_ENTRY void gfx_lo_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c);
/* gfx_xor.c (GFX_XOR_BANK) */
GFX_ENTRY void gfx_lo_xor_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c);
/* gfx_hires.c (GFX_HIRES_BANK) */
GFX_ENTRY void hires_clear(uint8_t c);
GFX_ENTRY void hires_plot(int16_t x, int16_t y, uint8_t c);
GFX_ENTRY void hires_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c);
GFX_ENTRY uint8_t hires_read(int16_t x, int16_t y);
GFX_ENTRY void hires_span(int16_t x0, int16_t x1, int16_t y, uint8_t c);
GFX_ENTRY uint16_t hires_scan(int16_t x, int16_t end, int16_t y, uint8_t c, bool want);
GFX_ENTRY bool hires_leaves(uint8_t c, uint8_t old);
GFX_ENTRY bool hires_solid(uint8_t c);
GFX_ENTRY void hires_colors(const uint8_t c[4]);
GFX_ENTRY void hires_dither(bool on);
GFX_ENTRY void gfx_mode_setup(uint8_t m); /* VERA, the four colours, clear, GFX_ON_MODE */
/* gfx.c: resident ways into 640x480, for the fill helpers in their bank */
uint8_t gfx_hi_read(int16_t x, int16_t y);
void gfx_hi_span(int16_t x0, int16_t x1, int16_t y, uint8_t c);
uint16_t gfx_hi_scan(int16_t x, int16_t end, int16_t y, uint8_t c, bool want);
bool gfx_hi_leaves(uint8_t c, uint8_t old);
bool gfx_hi_solid(uint8_t c);

static inline uint32_t gfx_lo_addr(uint16_t x, uint8_t y)
{
    /* y*320 = y*256 + y*64 */
    return ((uint32_t)y << 8) + ((uint16_t)y << 6) + x;
}

#endif
