/* flock.c — turtle's sprites X16 example: flock.h's turtles, each
   sprite read back from VERA's sprite attributes (sprite_seen), which
   must be what the host test prints (test/test_flock.c). The turtle's
   images (sprites/TURTLES.BIN, put in by images.s) are copied into RAM
   bank 1 and loaded from there, as a program would. Part of x16-kit
   (MIT licence; see ../README.md). Everything resident. */
#include <cbm.h>
#include <cx16.h>
#include <string.h>

#include "../../emutest/emutest.h"
#include "flock.h"

extern const uint8_t turtle_images[SPR_IMAGES_BYTES]; /* images.s */

/* sprite n's attributes from VRAM: its image's place (in 32-byte
   units, and whether 8 bpp), its centre, and shown (a z-depth) */
static void sprite_seen(uint8_t n, bool *shown, int16_t *x, int16_t *y, uint8_t *k)
{
    uint8_t a[8];
    uint32_t at = 0x1FC00UL + (uint16_t)n * 8;
    VERA.control = 0;
    VERA.address = (uint16_t)at;
    VERA.address_hi = (uint8_t)(at >> 16) | VERA_INC_1;
    for (uint8_t i = 0; i < 8; i++)
        a[i] = VERA.data0;
    uint16_t u = (uint16_t)(a[0] | (a[1] & 0x0F) << 8);
    int16_t sx = (int16_t)(a[2] | a[3] << 8), sy = (int16_t)(a[4] | a[5] << 8);
    if (sx >= 512) /* 10 bits */
        sx -= 1024;
    if (sy >= 512)
        sy -= 1024;
    *x = (int16_t)(sx + 8);
    *y = (int16_t)(sy + 8);
    *shown = (a[6] & 0x0C) != 0;
    /* the image back from its place (turtle_place.h's VRAM) */
    const uint16_t tu = (uint16_t)(SPR_VRAM_TURTLE >> 5), ru = (uint16_t)(SPR_VRAM_TRIANGLE >> 5);
    const uint16_t au = (uint16_t)(SPR_VRAM_SHAPES_A >> 5), bu = (uint16_t)(SPR_VRAM_SHAPES_B >> 5);
    if (a[1] & 0x80) { /* 8 bpp: a shape */
        uint16_t s = u >= bu ? (uint16_t)(SPR_SHAPES_IN_A + (u - bu) / 8) : (uint16_t)((u - au) / 8);
        *k = (uint8_t)(SPR_IMG_SHAPE + s);
    } else if (u >= tu) {
        *k = (uint8_t)((u - tu) / 4);
    } else {
        *k = (uint8_t)(SPR_IMG_TRIANGLE + (u - ru) / 4);
    }
}

int main(void)
{
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    cx16_k_screen_mode_set(0x80);
    RAM_BANK = 1; /* the images into bank 1, then into VRAM */
    memcpy((void *)0xA000, turtle_images, SPR_IMAGES_BYTES);
    RAM_BANK = 0;
    emutest_begin();
    spr_init();
    spr_load_images(1);
    flock();
    emutest_report();
    emutest_end();
    cx16_k_screen_mode_set(0x00);
    return 0;
}
