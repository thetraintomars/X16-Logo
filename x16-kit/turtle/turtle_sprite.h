/* turtle_sprite.h — the turtles' sprites on VERA: each turtle a 16x16
   sprite with an image for every 10 degrees of heading (a triangle's
   every 20), or one of SPR_SHAPES shapes of the program's own. Part of
   x16-kit (MIT licence; see README.md). From X16 Logo's hal/x16/sprite.c.
   The images are sprites/TURTLES.BIN (sprites/make_sprites.py): the
   program loads them into a RAM bank and spr_load_images copies them to
   VRAM. Settings (VRAM places, the program's hook): turtle_place.h. On
   a PC, turtle_sprite_host.c keeps the sprites' state for the program's
   screenshots. */
#ifndef TURTLE_SPRITE_H
#define TURTLE_SPRITE_H

#include <stdbool.h>
#include <stdint.h>

#include "turtle_place.h"

/* Turtle n (1..SPR_TURTLES) is hardware sprite n; sprite 0 is left for
   the mouse pointer. Nothing is kept per sprite: spr_set gives all of
   it each time. Image k: the turtle at heading 10 * k (k <
   SPR_HEADINGS), the triangle at heading 20 * (k - SPR_IMG_TRIANGLE),
   or shape k - SPR_IMG_SHAPE + 1. */
#define SPR_TURTLES 32
#define SPR_HEADINGS 36
#define SPR_TRI_HEADINGS 18
#define SPR_IMG_TRIANGLE 36
#define SPR_IMG_SHAPE 64
#define SPR_SHAPES 32 /* 16x16, 8 bpp */
#define SPR_SHAPE_TRIANGLE (SPR_SHAPES + 1) /* a turtle_state shape: the triangle */
#define SPR_IMAGES_BYTES ((SPR_HEADINGS + SPR_TRI_HEADINGS) * 128u) /* TURTLES.BIN */

/* Resident (spr_load_images switches RAM banks):
   spr_init: sprites on, every turtle's hidden. spr_shutdown: hidden,
   sprites off (before going back to BASIC).
   spr_set: sprite n centred on pixel (x, y), showing image k, or hidden.
   spr_move: only its place.
   spr_load_images: the turtle's 36 images then the triangle's 18 (4
   bpp, 128 bytes each, TURTLES.BIN) from RAM bank bank at $A000 into
   VRAM, used from then on (until then an image is shown as 8 bpp at
   the turtle's place: the program may put its own there). The RAM bank
   is put back.
   spr_shape_put_row, spr_shape_get_row: row r (0..15) of shape s
   (1..SPR_SHAPES), 16 colours, 0 transparent. */
void spr_init(void);
void spr_shutdown(void);
void spr_set(uint8_t n, int16_t x, int16_t y, uint8_t k, bool visible);
void spr_move(uint8_t n, int16_t x, int16_t y);
void spr_load_images(uint8_t bank);
void spr_shape_put_row(uint8_t s, uint8_t r, const uint8_t *px);
void spr_shape_get_row(uint8_t s, uint8_t r, uint8_t *px);
/* In TURTLE_BANK (turtle.c): the image for the current turtle's sprite,
   from its heading and shape (1..SPR_SHAPES, SPR_SHAPE_TRIANGLE, 0 the
   turtle): for a program's TURTLE_PLACE, as spr_set(turtle_num,
   turtle_px(turtle_cur.x), turtle_py(turtle_cur.y), spr_turtle_image(),
   true) */
uint8_t spr_turtle_image(void);

#if !defined(__mos__)
/* turtle_sprite_host.c: each sprite as last set (for a screenshot) and
   the shapes' pixels */
struct spr_host_state {
    bool visible;
    int16_t x, y;
    uint8_t k;
};
extern struct spr_host_state spr_host[SPR_TURTLES + 1];
extern uint8_t spr_host_shapes[SPR_SHAPES][16][16];
#endif

#endif
