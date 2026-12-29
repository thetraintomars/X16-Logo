/* pictures.h — the pictures both gfx's host test (test/test_gfx.c) and
   its X16 example (example/draw.c) draw, so their checksums must agree:
   the module's code is the same on both. Part of x16-kit (MIT licence;
   see ../README.md). */
#ifndef GFX_PICTURES_H
#define GFX_PICTURES_H

#include "gfx.h"

#include "gfx_io.h"

#if defined(GFX_FILL)
#define N_PICTURES 8
#else
#define N_PICTURES 4
#endif

/* the same palette on both, as 640x480's dithering depends on it: a
   colour cube of sorts, 12-bit 0xRGB */
static void set_palette(void)
{
    uint16_t i;
    for (i = 0; i < 256; i++)
        pal_set((uint8_t)i, (uint16_t)(((i >> 5) * 2) << 8 | (((i >> 2) & 7) * 2) << 4 | (i & 3) * 5));
}

/* picture n, on a cleared screen in its mode */
static void picture(uint8_t n)
{
    int16_t i;
    switch (n) {
    case 0: /* 320x240: a fan of lines and a box of points */
        gfx_set_mode(GFX_LORES);
        for (i = 0; i < 320; i += 16)
            gfx_line(160, 120, i, 0, (uint8_t)(i / 16 + 1));
        for (i = 0; i < 240; i += 12)
            gfx_line(160, 120, 319, i, (uint8_t)(i / 12 + 32));
        for (i = 0; i < 40; i++)
            gfx_plot((int16_t)(10 + i), (int16_t)(200 + i % 7), 200);
        gfx_line(-50, -50, 400, 300, 7); /* clipped */
        break;
    case 1: /* 320x240: XOR lines, the fill helpers' spans */
        gfx_set_mode(GFX_LORES);
        gfx_xor = GFX_XOR;
        for (i = 0; i < 240; i += 8)
            gfx_line(0, i, 319, (int16_t)(239 - i), 0x55);
        gfx_xor = 0;
#if defined(GFX_FILL)
        for (i = 20; i < 60; i++)
            gfx_span((int16_t)(i - 30), (int16_t)(i * 4), i, (uint8_t)i);
#endif
        break;
    case 2: /* 640x480: the four solid colours, and dithered ones */
        gfx_set_mode(GFX_HIRES);
        for (i = 0; i < 480; i += 6)
            gfx_line(0, i, 639, (int16_t)(479 - i), (uint8_t)(240 + (i / 6) % 4));
        for (i = 0; i < 64; i++)
            gfx_line((int16_t)(100 + i), 100, (int16_t)(100 + i), 300, (uint8_t)(i * 4));
        break;
    case 3: /* 640x480 without dithering, and an XOR trail */
        gfx_set_mode(GFX_HIRES);
        gfx_dither(false);
        for (i = 0; i < 64; i++)
            gfx_line(300, (int16_t)(50 + i * 5), 600, (int16_t)(60 + i * 5), (uint8_t)(i * 4));
        gfx_dither(true);
        gfx_xor = GFX_XOR_TAIL;
        gfx_line(0, 0, 639, 479, 241);
        gfx_line(639, 479, 0, 479, 241);
        gfx_xor = 0;
        break;
#if defined(GFX_FILL)
    case 4: /* 320x240: the flood fill, inside a box with a wall across */
        gfx_set_mode(GFX_LORES);
        gfx_line(40, 40, 200, 40, 9);
        gfx_line(200, 40, 200, 180, 9);
        gfx_line(200, 180, 40, 180, 9);
        gfx_line(40, 180, 40, 40, 9);
        gfx_line(40, 100, 150, 120, 9); /* a wall, with a gap at the right */
        gfx_flood(100, 60, 77);         /* above it, and through the gap below */
        gfx_flood(250, 200, 3);         /* outside the box */
        break;
    case 5: /* 640x480: a dithered fill over a colour its pattern has */
        gfx_set_mode(GFX_HIRES);
        for (i = 0; i < 6; i++)
            gfx_line((int16_t)(100 + i * 60), 50, (int16_t)(130 + i * 60), 400, 243);
        gfx_flood(320, 240, 100); /* a mix of solid colours */
        break;
    case 6: /* 320x240: rectangles (corners either way, one off the
               edge), text, and a star filled even-odd (its middle empty) */
    case 7: /* 640x480: the same, dithered and in the four colours */
        gfx_set_mode(n == 6 ? GFX_LORES : GFX_HIRES);
        gfx_rect(10, 10, 60, 40, n == 6 ? 20 : 100);
        gfx_rect(300, 230, 250, 200, n == 6 ? 40 : 242);
        gfx_rect(-5, 100, 20, 260, n == 6 ? 7 : 241);
        gfx_text(70, 30, "Hello, X16", 10, n == 6 ? 15 : 243);
        gfx_text(310, 60, "edge", 4, n == 6 ? 15 : 243); /* off the right in 320 */
        {
            static const int16_t sx[5] = {160, 199, 96, 224, 121}, sy[5] = {80, 200, 126, 126, 200};
            for (i = 0; i < 5; i++) {
                gfx_poly_x[i] = sx[i];
                gfx_poly_y[i] = sy[i];
            }
        }
        gfx_poly(5, n == 6 ? 9 : 120);
        break;
#endif
    }
}

#endif
