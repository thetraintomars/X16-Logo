/* sprite.c — the turtles' sprites on VERA (X16; hal.h spr_*). The
 * bitmap drawing that was in this file (gfx.c) is now x16-kit/gfx.
 */
#include "hal/hal.h"
#include "services/motion.h"   /* spr_note */
#include "vera.h"

/* ---- turtle sprite --------------------------------------------------- */

#if defined(LOGO_SELFTEST)
/* SELFTEST.PRG's turtle, as it has no TURTLES.BIN (LOGO.PRG loads the
   real images, spr_load_images, before any sprite is shown, so it
   doesn't keep this): a 16x16 arrow pointing up; '#' = body colour,
   '+' = outline, '.' = clear */
static const char turtle_img[16][17] = {
    ".......++.......",
    "......+##+......",
    "......+##+......",
    ".....+####+.....",
    ".....+####+.....",
    "....+######+....",
    "....+######+....",
    "...+########+...",
    "...+########+...",
    "..+##########+..",
    "..+##########+..",
    ".+############+.",
    ".+#####++#####+.",
    "+#####+..+#####+",
    "+####+....+####+",
    "+++++......+++++",
};
#endif

static bool spr_4bpp;   /* the turtle images are loaded (else SELFTEST's arrow) */

/* Sprite images are 32-byte aligned and VERA takes their address / 32
   (12 bits), so image places are kept in those units: 16-bit sums,
   which keeps this resident code small. */
#define UNITS(a) ((uint16_t)((a) >> 5))

/* shape s's image (1..SPR_SHAPES, in two areas: vera.h), in units */
static __attribute__((noinline)) uint16_t shape_units(uint8_t s)
{
    --s;
    if (s < SHAPES_IN_A)
        return UNITS(VRAM_SHAPES_A) + s * 8u;   /* 256 bytes = 8 units */
    return UNITS(VRAM_SHAPES_B) + (uint8_t)(s - SHAPES_IN_A) * 8u;
}

/* data port 0 at row r of shape s. Shapes start on 256-byte
   boundaries, so adding the row (r * 16 < 256) never carries out of
   the low byte: the address is units << 5 in 17 bits, written as
   vera_addr0 would without 32-bit sums. */
static __attribute__((noinline)) void shape_row_addr(uint8_t s, uint8_t r)
{
    uint16_t u = shape_units(s);
    VERA.control = 0;   /* ADDRSEL = 0 */
    VERA.address = (uint16_t)(u << 5) | (uint8_t)(r << 4);
    VERA.address_hi = (uint8_t)(u >> 11) | VERA_INC_1;
}

void spr_set(uint8_t n, int16_t x, int16_t y, uint8_t k, bool visible)
{
    uint16_t img = UNITS(VRAM_TURTLE);   /* the arrow, until the images load */
    bool b8 = !spr_4bpp;
    if (k >= SPR_IMG_SHAPE) {
        img = shape_units((uint8_t)(k - SPR_IMG_SHAPE + 1));
        b8 = true;
    } else if (spr_4bpp) {
        if (k >= SPR_IMG_TRIANGLE)
            img = UNITS(VRAM_TRIANGLE) + (uint8_t)(k - SPR_IMG_TRIANGLE) * 4u;   /* 128 bytes */
        else
            img += k * 4u;
    }
    uint16_t sx = (uint16_t)(x - 8) & 0x3FF;
    uint16_t sy = (uint16_t)(y - 8) & 0x3FF;
    vera_addr0(VRAM_SPRATTR + (uint16_t)n * 8, VERA_INC_1);
    VERA.data0 = (uint8_t)img;                                 /* addr 12:5 */
    VERA.data0 = (b8 ? 0x80 : 0) | (uint8_t)(img >> 8);        /* 16:13, 8bpp flag */
    VERA.data0 = (uint8_t)sx;
    VERA.data0 = (uint8_t)(sx >> 8);
    VERA.data0 = (uint8_t)sy;
    VERA.data0 = (uint8_t)(sy >> 8);
    VERA.data0 = visible ? (2 << 2) : 0;   /* z-depth 2: between the layers */
    VERA.data0 = (1 << 6) | (1 << 4);      /* 16x16, palette offset 0 */
#if !defined(LOGO_SELFTEST)   /* (the hardware self-test has no Logo) */
    spr_note(n, x, y, visible);            /* for WHEN [touching ...] */
#endif
}

void spr_move(uint8_t n, int16_t x, int16_t y)
{
    uint16_t sx = (uint16_t)(x - 8) & 0x3FF;
    uint16_t sy = (uint16_t)(y - 8) & 0x3FF;
    vera_addr0(VRAM_SPRATTR + (uint16_t)n * 8 + 2, VERA_INC_1);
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

void spr_init_x16(void)
{
#if defined(LOGO_SELFTEST)
    vera_addr0(VRAM_TURTLE, VERA_INC_1);
    for (uint8_t r = 0; r < 16; ++r)
        for (uint8_t c = 0; c < 16; ++c) {
            char p = turtle_img[r][c];
            VERA.data0 = p == '#' ? 5 /* green */ : p == '+' ? 1 /* white */ : 0;
        }
#endif
    spr_4bpp = false;
    spr_hide_all();
    vera_sprites_enable(1);
}

/* on the way out: hidden, so they don't come back if BASIC turns the
   sprites on again (for the mouse pointer) */
void spr_shutdown_x16(void)
{
    spr_hide_all();
    vera_sprites_enable(0);
}

__attribute__((noinline))   /* switches banks: must stay resident (core/bank.h) */
void spr_load_images(uint8_t bank)
{
    uint8_t saved = RAM_BANK;
    RAM_BANK = bank;
    /* the turtle's images, then (at i == the turtle's size) the
       triangle's, which go to their own place */
    const uint8_t *src = (const uint8_t *)0xA000;
    vera_addr0(VRAM_TURTLE, VERA_INC_1);
    for (uint16_t i = 0; i < (SPR_HEADINGS + SPR_TRI_HEADINGS) * 128u; ++i) {
        if (i == SPR_HEADINGS * 128u)
            vera_addr0(VRAM_TRIANGLE, VERA_INC_1);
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
