/* turtle_sprite.c — the turtles' sprites on VERA (turtle_sprite.h), on
   the X16, on x16-kit/sprite (which writes VERA's attributes and loads
   the images); resident. Part of x16-kit (MIT licence; see README.md).
   From X16 Logo's hal/x16/sprite.c. VRAM places: turtle_place.h. */
#include "turtle_place.h"
#if defined(__mos__)
#include <cx16.h>

#include "sprite.h"
#include "turtle_sprite.h"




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
   a 17-bit address would, without 32-bit sums. */
static __attribute__((noinline)) void shape_row_addr(uint8_t s, uint8_t r)
{
    uint16_t u = shape_units(s);
    VERA.control = 0;   /* ADDRSEL = 0 */
    VERA.address = (uint16_t)(u << 5) | (uint8_t)(r << 4);
    VERA.address_hi = (uint8_t)(u >> 11) | VERA_INC_1;
}

void spr_set(uint8_t n, int16_t x, int16_t y, uint8_t k, bool visible)
{
    uint16_t img = UNITS(SPR_VRAM_TURTLE); /* the 8 bpp image there, until the images load */
    bool b8 = !spr_4bpp;
    if (k >= SPR_IMG_SHAPE) {
        img = shape_units((uint8_t)(k - SPR_IMG_SHAPE + 1));
        b8 = true;
    } else if (spr_4bpp) {
        if (k >= SPR_IMG_TRIANGLE)
            img = UNITS(SPR_VRAM_TRIANGLE) + (uint8_t)(k - SPR_IMG_TRIANGLE) * 4u; /* 128 bytes */
        else
            img += k * 4u;
    }
    /* centred on (x, y); between the layers; 16x16 (x16-kit/sprite) */
    sprite_put(n, (uint16_t)(img | (b8 ? SPR_8BPP : 0)), (int16_t)(x - 8), (int16_t)(y - 8),
               visible ? SPR_B6(0, SPR_MIDDLE, 0) : 0, SPR_B7(SPR_SIZE16, SPR_SIZE16, 0));
    SPR_NOTE(n, x, y, visible); /* the program's (Logo: WHEN [touching ...]) */
}

void spr_move(uint8_t n, int16_t x, int16_t y) { sprite_move(n, (int16_t)(x - 8), (int16_t)(y - 8)); }

void spr_init(void)
{
    spr_4bpp = false;
    sprite_init(); /* every sprite off, sprites on */
}

/* on the way out: off, so they don't come back if BASIC turns the
   sprites on again (for the mouse pointer) */
void spr_shutdown(void) { sprite_shutdown(); }

/* the turtle's images, then the triangle's, which go to their own place
   (x16-kit/sprite: resident, as it switches RAM banks) */
void spr_load_images(uint8_t bank)
{
    sprite_load_bank(SPR_VRAM_TURTLE, bank, 0, SPR_HEADINGS * 128u);
    sprite_load_bank(SPR_VRAM_TRIANGLE, bank, SPR_HEADINGS * 128u, SPR_TRI_HEADINGS * 128u);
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
