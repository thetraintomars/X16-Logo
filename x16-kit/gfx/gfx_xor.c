/* gfx_xor.c — 320x240 lines that XOR (gfx_xor): GFX_XOR_BANK, if
   defined (gfx_place.h), reached through gfx.c. Part of x16-kit (MIT
   licence; see README.md). The same walk as gfx_lores.c, each pixel
   read and written back XORed; GFX_XOR_TAIL leaves out the first. */
#include "gfx_place.h"
#if defined(__mos__) && defined(GFX_XOR_BANK)
GFX_PLACE(GFX_XOR_BANK)
#endif

#include "gfx.h"
#include "gfx_int.h"
#include "gfx_io.h"

GFX_ENTRY void gfx_lo_xor_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c)
{
    int16_t dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int16_t dy = y1 > y0 ? y0 - y1 : y1 - y0; /* negative */
    int8_t sx = x0 < x1 ? 1 : -1;
    int8_t sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy;
    bool skip = gfx_xor == GFX_XOR_TAIL && (x0 != x1 || y0 != y1);
    for (;;) {
        int16_t e2;
        if (!skip && (uint16_t)x0 < GFX_WIDTH && (uint16_t)y0 < GFX_HEIGHT) {
            uint8_t v;
            vr_seek(GFX_VRAM_BITMAP + gfx_lo_addr((uint16_t)x0, (uint8_t)y0), VR_STAY);
            v = vr_get();
            vr_put(v ^ c);
        }
        skip = false;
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
