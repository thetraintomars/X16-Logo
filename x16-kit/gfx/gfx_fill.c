/* gfx_fill.c — the fill helpers, with GFX_FILL: read, span, scan,
   leaves, solid; and a filled rectangle (gfx_rect). GFX_FILL_BANK if defined (gfx_place.h), called from
   code there (a flood fill); in 640x480 they go on through gfx.c's
   resident gfx_hi_* to gfx_hires.c. Part of x16-kit (MIT licence; see
   README.md). */
#include "gfx_place.h"
#if defined(GFX_FILL)
#if defined(__mos__) && defined(GFX_FILL_BANK)
GFX_PLACE(GFX_FILL_BANK)
#endif

#include "gfx.h"
#include "gfx_int.h"
#include "gfx_io.h"

GFX_ENTRY void gfx_span(int16_t x0, int16_t x1, int16_t y, uint8_t color)
{
    int16_t x;
#if !defined(GFX_NO_HIRES)
    if (gfx_m) {
        gfx_hi_span(x0, x1, y, color);
        return;
    }
#endif
    if ((uint16_t)y >= GFX_HEIGHT || x1 < 0 || x0 >= GFX_WIDTH)
        return;
    if (x0 < 0)
        x0 = 0;
    if (x1 >= GFX_WIDTH)
        x1 = GFX_WIDTH - 1;
    vr_seek(GFX_VRAM_BITMAP + gfx_lo_addr((uint16_t)x0, (uint8_t)y), VR_NEXT);
    for (x = x0; x <= x1; ++x)
        vr_put(color);
}

/* a filled rectangle, corners (x0, y0) and (x1, y1) in either order,
   clipped: a span for each row */
GFX_ENTRY void gfx_rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color)
{
    if (x1 < x0) {
        int16_t t = x0;
        x0 = x1;
        x1 = t;
    }
    if (y1 < y0) {
        int16_t t = y0;
        y0 = y1;
        y1 = t;
    }
    if (y0 < 0)
        y0 = 0;
    int16_t h = (int16_t)gfx_height();
    if (y1 >= h)
        y1 = (int16_t)(h - 1);
    for (int16_t y = y0; y <= y1; y++)
        gfx_span(x0, x1, y, color);
}

/* one VRAM address set, then the data port read with auto-increment or
   -decrement: far faster than gfx_read for each pixel */
GFX_ENTRY uint16_t gfx_scan(int16_t x, int16_t end, int16_t y, uint8_t color, bool want)
{
    bool right;
    uint16_t n, i = 0;
#if !defined(GFX_NO_HIRES)
    if (gfx_m)
        return gfx_hi_scan(x, end, y, color, want);
#endif
    right = end >= x;
    n = (uint16_t)(right ? end - x : x - end) + 1; /* pixels to look at */
    vr_seek(GFX_VRAM_BITMAP + gfx_lo_addr((uint16_t)x, (uint8_t)y), right ? VR_NEXT : VR_BACK);
    while (i < n && (vr_get() == color) != want) /* each read steps */
        ++i;
    return i;
}

GFX_ENTRY uint8_t gfx_read(int16_t x, int16_t y)
{
#if !defined(GFX_NO_HIRES)
    if (gfx_m)
        return gfx_hi_read(x, y);
#endif
    if ((uint16_t)x >= GFX_WIDTH || (uint16_t)y >= GFX_HEIGHT)
        return 0;
    vr_seek(GFX_VRAM_BITMAP + gfx_lo_addr((uint16_t)x, (uint8_t)y), VR_STAY);
    return vr_get();
}

GFX_ENTRY bool gfx_leaves(uint8_t color, uint8_t old)
{
#if !defined(GFX_NO_HIRES)
    if (gfx_m)
        return gfx_hi_leaves(color, old);
#endif
    return color == old;
}

GFX_ENTRY bool gfx_solid(uint8_t color)
{
#if !defined(GFX_NO_HIRES)
    if (gfx_m)
        return gfx_hi_solid(color);
#endif
    (void)color;
    return true;
}
#endif
