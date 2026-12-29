/* show.h — what both sprite's host test (test/test_sprite.c) and its X16
   example (example/show.c) do and print: images allocated and loaded,
   sprites set whole and one thing at a time, then every sprite's
   attributes and the images as VERA has them (read back) or the PC's
   stand-in. Part of x16-kit (MIT licence; see ../README.md). */
#ifndef SPRITE_SHOW_H
#define SPRITE_SHOW_H

#include <stdio.h>

#include "sprite.h"

/* a byte of VRAM, as it is now; a frame (VERA's collisions checked) */
static uint8_t vram_byte(uint32_t a);
static void wait_frame(void);

static uint16_t sum_add(uint16_t s, uint8_t b) { return (uint16_t)(s * 31 + b); }

/* collisions: two solid 16x16 sprites (VERA compares pixels: these
   have no transparent ones, so the PC's boxes give the same) */
static void collide(void)
{
    static uint8_t solid[128];
    uint16_t s;
    for (uint8_t i = 0; i < 128; i++)
        solid[i] = 0x11;
    sprite_alloc(128, &s);
    sprite_load((uint32_t)s << 5, solid, 128);
    for (uint8_t n = 1; n < SPRITES; n++) /* only these two shown */
        sprite_depth(n, SPR_OFF);
    sprite_put(10, s, 100, 100, SPR_B6(3, SPR_FRONT, 0), SPR_B7(SPR_SIZE16, SPR_SIZE16, 0));
    sprite_put(11, s, 108, 104, SPR_B6(6, SPR_FRONT, 0), SPR_B7(SPR_SIZE16, SPR_SIZE16, 0));
    sprite_put(12, s, 140, 100, SPR_B6(8, SPR_FRONT, 0), SPR_B7(SPR_SIZE16, SPR_SIZE16, 0));
    sprite_hits(true);
    wait_frame();
    wait_frame();
    printf("overlapping: hits %u, 10-11 %u 10-12 %u, hit by 10: %u\n", sprite_hits(true),
           sprite_overlap(10, 11), sprite_overlap(10, 12), sprite_hit(10, 1, 127));
    sprite_move(11, 300, 200); /* apart */
    wait_frame();
    sprite_hits(true);
    wait_frame();
    wait_frame();
    printf("apart: hits %u, hit by 10: %u\n", sprite_hits(true), sprite_hit(10, 1, 127));
    sprite_move(12, 110, 110); /* 10 and 12 overlap, but their masks don't share a bit */
    sprite_depth(11, SPR_OFF);
    sprite_move(11, 100, 100); /* (off: not counted) */
    wait_frame();
    sprite_hits(true);
    wait_frame();
    printf("masks apart: hits %u, 10-12 %u, 10-11 %u\n", sprite_hits(true), sprite_overlap(10, 12),
           sprite_overlap(10, 11));
}

static void show(void)
{
    static uint8_t img[512];
    uint16_t a, b, c, i;
    uint8_t attr[8];
    sprite_init();
    for (i = 0; i < sizeof img; i++)
        img[i] = (uint8_t)(i * 7 + (i >> 5));
    printf("alloc: %u", sprite_alloc(512, &a));          /* 32x32, 4 bpp */
    printf(" %u", sprite_alloc(100, &b));                /* rounded to 128 */
    printf(" %u", sprite_alloc(20000, &c));              /* too big */
    printf(" at %04X %04X\n", a, b);
    sprite_load((uint32_t)a << 5, img, 512);
    sprite_load((uint32_t)b << 5, img + 7, 100);
    /* whole: sizes, depths, flips, palettes, places off the edges */
    sprite_put(1, a, 10, 20, SPR_B6(1, SPR_MIDDLE, 0), SPR_B7(SPR_SIZE32, SPR_SIZE32, 0));
    sprite_put(2, (uint16_t)(b | SPR_8BPP), -5, 300, SPR_B6(2, SPR_FRONT, SPR_FLIP_H),
               SPR_B7(SPR_SIZE8, SPR_SIZE16, 3));
    sprite_put(127, a, 511, -512, SPR_B6(15, SPR_BACK, SPR_FLIP_H | SPR_FLIP_V),
               SPR_B7(SPR_SIZE64, SPR_SIZE8, 15));
    /* one thing at a time */
    sprite_move(1, 100, 200);
    sprite_depth(2, SPR_OFF);
    sprite_flip(2, SPR_FLIP_V);
    sprite_mask(1, 9);
    sprite_size(127, SPR_SIZE16, SPR_SIZE32);
    sprite_palette(1, 7);
    sprite_put(3, a, 0, 0, 0, 0); /* (all of it known: VERA's bytes at start-up may be anything) */
    sprite_image(3, (uint16_t)(a + 4));
    for (uint8_t n = 1; n <= 3; n++) {
        sprite_get(n, attr);
        printf("sprite %u:", n);
        for (i = 0; i < 8; i++)
            printf(" %02X", attr[i]);
        printf("\n");
    }
    sprite_get(127, attr);
    printf("sprite 127:");
    for (i = 0; i < 8; i++)
        printf(" %02X", attr[i]);
    printf("\n");
    /* every sprite's depth (all others off), and the images */
    uint16_t s = 0;
    for (uint16_t n = 0; n < SPRITES; n++) {
        sprite_get((uint8_t)n, attr);
        s = sum_add(s, (uint8_t)(attr[6] & 0x0C));
    }
    printf("depths: %04X\n", s);
    s = 0;
    for (i = 0; i < 512; i++)
        s = sum_add(s, vram_byte(((uint32_t)a << 5) + i));
    for (i = 0; i < 100; i++)
        s = sum_add(s, vram_byte(((uint32_t)b << 5) + i));
    printf("images: %04X\n", s);
    collide();
    sprite_shutdown();
    sprite_get(1, attr);
    printf("after shutdown: depth %u\n", (attr[6] >> 2) & 3);
}

#endif
