/* flock.h — what both turtle's sprites host test (test/test_flock.c) and
   its X16 example (example/flock.c) do, and print: several turtles,
   their sprites placed by the TURTLE_PLACE hook (example/many/
   turtle_config.h), each sprite as it ends up. On the X16 the sprite is
   read back from VERA (flock.c sprite_seen), on a PC from the stand-in
   (spr_host): both must print the same. Part of x16-kit (MIT licence;
   see ../README.md). */
#ifndef TURTLE_FLOCK_H
#define TURTLE_FLOCK_H

#include <stdio.h>

#include "gfx.h"
#include "turtle.h"
#include "turtle_sprite.h"

/* sprite n as it is now: shown, its centre and image */
static void sprite_seen(uint8_t n, bool *shown, int16_t *x, int16_t *y, uint8_t *k);

void flock_place(void)
{
    if (turtle_cur.shown)
        spr_set(turtle_num, turtle_px(turtle_cur.x), turtle_py(turtle_cur.y), spr_turtle_image(),
                true);
}

static void show_sprites(const char *when)
{
    printf("%s:\n", when);
    for (uint8_t n = 1; n <= 3; n++) {
        bool s;
        int16_t x, y;
        uint8_t k;
        sprite_seen(n, &s, &x, &y, &k);
        printf("  sprite %u: %s at %d %d image %u\n", n, s ? "shown" : "hidden", x, y, k);
    }
}

static void flock(void)
{
    static const uint8_t row[16] = {0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0, 0};
    uint8_t px[16];
    gfx_set_mode(GFX_LORES); /* (spr_init and the images: the caller's) */
    turtle_init();
    turtles_reset();
    flock_place(); /* turtle 1, at home */
    /* turtle 1: a few moves and turns, its image following the heading */
    turtle_forward(FIX16(40));
    turtle_right(FIX16(95));
    turtle_forward(FIX16(30));
    printf("turtle 1 image at 95 degrees: %u\n", spr_turtle_image());
    /* turtle 2: shown, the triangle (an image every 20 degrees) */
    turtle_swap_in(2);
    turtle_cur.shape = SPR_SHAPE_TRIANGLE;
    turtle_show(true);
    turtle_right(FIX16(-50));
    turtle_forward(FIX16(60));
    /* turtle 3: a shape of the program's own, which doesn't turn */
    for (uint8_t r = 0; r < 16; r++)
        spr_shape_put_row(5, r, row);
    spr_shape_get_row(5, 7, px);
    printf("shape 5 row 7: %u %u %u\n", px[0], px[2], px[15]);
    turtle_swap_in(3);
    turtle_cur.shape = 5;
    turtle_show(true);
    turtle_setxy(FIX16(-70), FIX16(-30));
    turtle_right(FIX16(33));
    show_sprites("after moving");
    /* back to turtle 1, still where it was; then everyone home */
    turtle_swap_in(1);
    printf("turtle 1 back at %d %d\n", (int16_t)(turtle_x() >> 16), (int16_t)(turtle_y() >> 16));
    printf("turtle 2 stored at %d %d\n", (int16_t)(turtle_slot(2)->x >> 16),
           (int16_t)(turtle_slot(2)->y >> 16));
    turtles_home_all();
    show_sprites("all home");
    spr_shutdown();
}

#endif
