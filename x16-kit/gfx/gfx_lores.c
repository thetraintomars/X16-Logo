/* gfx_lores.c — 320x240 plot and line: GFX_LORES_BANK, if defined
   (gfx_place.h), reached through gfx.c. Part of x16-kit (MIT licence;
   see README.md). One pixel per byte, row by row from VRAM 0. */
#include "gfx_place.h"
#if defined(__mos__) && defined(GFX_LORES_BANK)
GFX_PLACE(GFX_LORES_BANK)
#endif

#include "gfx.h"
#include "gfx_int.h"
#include "gfx_io.h"

/* a pixel; inline: it is the line loop's inner step */
static inline __attribute__((always_inline)) void lo_plot(int16_t x, int16_t y, uint8_t c)
{
    if ((uint16_t)x >= GFX_WIDTH || (uint16_t)y >= GFX_HEIGHT)
        return;
    vr_seek(GFX_VRAM_BITMAP + gfx_lo_addr((uint16_t)x, (uint8_t)y), VR_STAY);
    vr_put(c);
}

GFX_ENTRY void gfx_lo_plot(int16_t x, int16_t y, uint8_t c) { lo_plot(x, y, c); }

/* Bresenham's walk: the same pixels on every platform */
GFX_ENTRY void gfx_lo_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c)
{
    int16_t dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int16_t dy = y1 > y0 ? y0 - y1 : y1 - y0; /* negative */
    int8_t sx = x0 < x1 ? 1 : -1;
    int8_t sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy;
    for (;;) {
        int16_t e2;
        lo_plot(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            break;
        e2 = err * 2;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}
