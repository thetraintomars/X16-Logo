/* gfx.c — gfx's resident part: the mode, and the entry points that map
   each part's bank (gfx_place.h) and put the caller's back, so they may
   be called from anywhere. Part of x16-kit (MIT licence; see README.md).

   Plot and line are one routine each that looks at the mode and gfx_xor:
   320x240 is gfx_lores.c (XOR lines gfx_xor.c), 640x480 gfx_hires.c. A
   plot that XORs, and every plot in 640x480, is drawn as a line one
   pixel long: hires_line draws exactly hires_plot's pixel then, so one
   bank choice serves both (and resident room is saved). */
#include "gfx.h"
#include "gfx_int.h"
#include "gfx_io.h"

GFX_ZP uint8_t gfx_m;   /* GFX_LORES / GFX_HIRES */
GFX_ZP uint8_t gfx_xor; /* GFX_XOR, GFX_XOR_TAIL */

void gfx_clear(uint8_t color)
{
    uint16_t row;
#if !defined(GFX_NO_HIRES)
    if (gfx_m) {
        GFX_IN_HIRES;
        hires_clear(color);
        GFX_OUT_HIRES;
        return;
    }
#endif
    vr_seek(GFX_VRAM_BITMAP, VR_NEXT);
    for (row = 0; row < 300; ++row) { /* 76800 = 300 * 256 */
        uint8_t i = 0;
        do
            vr_put(color);
        while (++i);
    }
}

GFX_ENTRY void gfx_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color)
{
#if !defined(GFX_NO_HIRES)
    if (gfx_m) {
        GFX_IN_HIRES;
        hires_line(x0, y0, x1, y1, color);
        GFX_OUT_HIRES;
        return;
    }
#endif
    if (gfx_xor) {
        GFX_IN_XOR;
        gfx_lo_xor_line(x0, y0, x1, y1, color);
        GFX_OUT_XOR;
        return;
    }
    {
        GFX_IN_LORES;
        gfx_lo_line(x0, y0, x1, y1, color);
        GFX_OUT_LORES;
    }
}

GFX_ENTRY void gfx_plot(int16_t x, int16_t y, uint8_t color)
{
    if (gfx_xor || gfx_m) {
        gfx_line(x, y, x, y, color);
        return;
    }
    {
        GFX_IN_LORES;
        gfx_lo_plot(x, y, color);
        GFX_OUT_LORES;
    }
}

uint32_t gfx_checksum(void)
{
    uint16_t s1 = 0, s2 = 0, row;
    vr_seek(GFX_VRAM_BITMAP, VR_NEXT);
    for (row = 0; row < 300; ++row) { /* 76800 = 300 * 256 */
        uint8_t i = 0;
        do {
            s1 += vr_get();
            s2 += s1;
        } while (++i);
    }
    return ((uint32_t)s2 << 16) | s1;
}

#if defined(GFX_NO_HIRES)
GFX_ENTRY void gfx_set_mode(uint8_t m)
{
    (void)m;
    gfx_clear(0);
}
GFX_ENTRY void gfx_hires_colors(const uint8_t c[4]) { (void)c; }
GFX_ENTRY void gfx_dither(bool on) { (void)on; }
#else
GFX_ENTRY void gfx_set_mode(uint8_t m)
{
    if (!GFX_MODE_ALLOWED(m)) {
        gfx_clear(0);
        return;
    }
    {
        GFX_IN_HIRES;
        gfx_mode_setup(m);
        GFX_OUT_HIRES;
    }
}
GFX_ENTRY void gfx_hires_colors(const uint8_t c[4])
{
    GFX_IN_HIRES;
    hires_colors(c);
    GFX_OUT_HIRES;
}
GFX_ENTRY void gfx_dither(bool on)
{
    GFX_IN_HIRES;
    hires_dither(on);
    GFX_OUT_HIRES;
}

#if defined(GFX_FILL)
/* the fill helpers' ways into 640x480 (gfx_fill.c, in its own bank,
   can't map another itself) */
GFX_ENTRY uint8_t gfx_hi_read(int16_t x, int16_t y)
{
    uint8_t r;
    GFX_IN_HIRES;
    r = hires_read(x, y);
    GFX_OUT_HIRES;
    return r;
}
GFX_ENTRY void gfx_hi_span(int16_t x0, int16_t x1, int16_t y, uint8_t c)
{
    GFX_IN_HIRES;
    hires_span(x0, x1, y, c);
    GFX_OUT_HIRES;
}
GFX_ENTRY uint16_t gfx_hi_scan(int16_t x, int16_t end, int16_t y, uint8_t c, bool want)
{
    uint16_t r;
    GFX_IN_HIRES;
    r = hires_scan(x, end, y, c, want);
    GFX_OUT_HIRES;
    return r;
}
GFX_ENTRY bool gfx_hi_leaves(uint8_t c, uint8_t old)
{
    bool r;
    GFX_IN_HIRES;
    r = hires_leaves(c, old);
    GFX_OUT_HIRES;
    return r;
}
GFX_ENTRY bool gfx_hi_solid(uint8_t c)
{
    bool r;
    GFX_IN_HIRES;
    r = hires_solid(c);
    GFX_OUT_HIRES;
    return r;
}
#endif
#endif
