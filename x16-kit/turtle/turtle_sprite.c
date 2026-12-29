/* turtle_sprite.c — the turtles' sprites on VERA (turtle_sprite.h), on
   the X16; resident (spr_load_images switches RAM banks). Part of
   x16-kit (MIT licence; see README.md). From X16 Logo's hal/x16/
   sprite.c. VRAM places: turtle_place.h. */
#include "turtle_place.h"
#if defined(__mos__)
#include <cx16.h>

#include "turtle_sprite.h"

#if !defined(RAM_BANK)
#define RAM_BANK (*(volatile uint8_t *)0x00)
#endif

#define VRAM_SPRATTR 0x1FC00UL /* sprite attributes, 8 bytes each */

/* data port 0 at VRAM address a, with VERA's auto-step step */
static inline void psprite_at(uint32_t a, uint8_t step)
{
    VERA.control = 0; /* ADDRSEL 0 */
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)((a >> 16) & 1) | step;
}

static bool spr_4bpp;   /* the turtle images are loaded (else an 8 bpp image at SPR_VRAM_TURTLE) */

/* Sprite images are 32-byte aligned and VERA takes their address / 32
   (12 bits), so image places are kept in those units: 16-bit sums,
   which keeps this resident code small. */
#define UNITS(a) ((uint16_t)((a) >> 5))

/* shape s's image (1..SPR_SHAPES, in two areas: turtle_place.h), in units */
static __attribute__((noinline)) uint16_t shape_units(uint8_t s)
{
    --s;
    if (s < SPR_SHAPES_IN_A)
        return UNITS(SPR_VRAM_SHAPES_A) + s * 8u;   /* 256 bytes = 8 units */
    return UNITS(SPR_VRAM_SHAPES_B) + (uint8_t)(s - SPR_SHAPES_IN_A) * 8u;
}

/* data port 0 at row r of shape s. Shapes start on 256-byte
   boundaries, so adding the row (r * 16 < 256) never carries out of
   the low byte: the address is units << 5 in 17 bits, written as
   psprite_at would without 32-bit sums. */
static __attribute__((noinline)) void shape_row_addr(uint8_t s, uint8_t r)
{
    uint16_t u = shape_units(s);
    VERA.control = 0;   /* ADDRSEL = 0 */
    VERA.address = (uint16_t)(u << 5) | (uint8_t)(r << 4);
    VERA.address_hi = (uint8_t)(u >> 11) | VERA_INC_1;
}

void spr_set(uint8_t n, int16_t x, int16_t y, uint8_t k, bool visible)
{
    uint16_t img = UNITS(SPR_VRAM_TURTLE);   /* the arrow, until the images load */
    bool b8 = !spr_4bpp;
    if (k >= SPR_IMG_SHAPE) {
        img = shape_units((uint8_t)(k - SPR_IMG_SHAPE + 1));
        b8 = true;
    } else if (spr_4bpp) {
        if (k >= SPR_IMG_TRIANGLE)
            img = UNITS(SPR_VRAM_TRIANGLE) + (uint8_t)(k - SPR_IMG_TRIANGLE) * 4u;   /* 128 bytes */
        else
            img += k * 4u;
    }
    uint16_t sx = (uint16_t)(x - 8) & 0x3FF;
    uint16_t sy = (uint16_t)(y - 8) & 0x3FF;
    psprite_at(VRAM_SPRATTR + (uint16_t)n * 8, VERA_INC_1);
    VERA.data0 = (uint8_t)img;                                 /* addr 12:5 */
    VERA.data0 = (b8 ? 0x80 : 0) | (uint8_t)(img >> 8);        /* 16:13, 8bpp flag */
    VERA.data0 = (uint8_t)sx;
    VERA.data0 = (uint8_t)(sx >> 8);
    VERA.data0 = (uint8_t)sy;
    VERA.data0 = (uint8_t)(sy >> 8);
    VERA.data0 = visible ? (2 << 2) : 0;   /* z-depth 2: between the layers */
    VERA.data0 = (1 << 6) | (1 << 4);      /* 16x16, palette offset 0 */
    SPR_NOTE(n, x, y, visible);            /* the program's (Logo: WHEN [touching ...]) */
}

void spr_move(uint8_t n, int16_t x, int16_t y)
{
    uint16_t sx = (uint16_t)(x - 8) & 0x3FF;
    uint16_t sy = (uint16_t)(y - 8) & 0x3FF;
    psprite_at(VRAM_SPRATTR + (uint16_t)n * 8 + 2, VERA_INC_1);
    VERA.data0 = (uint8_t)sx;
    VERA.data0 = (uint8_t)(sx >> 8);
    VERA.data0 = (uint8_t)sy;
    VERA.data0 = (uint8_t)(sy >> 8);
}

/* every turtle sprite hidden */
static void spr_hide_all(void)
{
    for (uint8_t n = 1; n <= SPR_TURTLES; ++n)
        spr_set(n, 0, 0, 0, false);
}

void spr_init(void)
{
    spr_4bpp = false;
    spr_hide_all();
    vera_sprites_enable(1);
}

/* on the way out: hidden, so they don't come back if BASIC turns the
   sprites on again (for the mouse pointer) */
void spr_shutdown(void)
{
    spr_hide_all();
    vera_sprites_enable(0);
}

__attribute__((noinline)) /* switches banks: must stay resident */
void spr_load_images(uint8_t bank)
{
    uint8_t saved = RAM_BANK;
    RAM_BANK = bank;
    /* the turtle's images, then (at i == the turtle's size) the
       triangle's, which go to their own place */
    const uint8_t *src = (const uint8_t *)0xA000;
    psprite_at(SPR_VRAM_TURTLE, VERA_INC_1);
    for (uint16_t i = 0; i < (SPR_HEADINGS + SPR_TRI_HEADINGS) * 128u; ++i) {
        if (i == SPR_HEADINGS * 128u)
            psprite_at(SPR_VRAM_TRIANGLE, VERA_INC_1);
        VERA.data0 = src[i];
    }
    RAM_BANK = saved;
    spr_4bpp = true;
}

void spr_shape_put_row(uint8_t s, uint8_t r, const uint8_t *px)
{
    shape_row_addr(s, r);
    for (uint8_t i = 0; i < 16; ++i)
        VERA.data0 = px[i];
}

void spr_shape_get_row(uint8_t s, uint8_t r, uint8_t *px)
{
    shape_row_addr(s, r);
    for (uint8_t i = 0; i < 16; ++i)
        px[i] = VERA.data0;
}
#endif
