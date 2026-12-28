/* drawings.h — what both turtle's host test (test/test_turtle.c) and its
   X16 example (example/walk.c) draw, and print: each picture's checksum
   (x16-kit/gfx's), which must be the same on both, and where the turtle
   ended. Part of x16-kit (MIT licence; see ../README.md). One turtle, no
   hooks (no turtle_config.h). */
#ifndef TURTLE_DRAWINGS_H
#define TURTLE_DRAWINGS_H

#include <stdio.h>

#include "gfx.h"
#include "turtle.h"

#define N_DRAWINGS 6

/* a fix16 to a whole number, rounded, for printing */
static int16_t whole(fix16 v) { return (int16_t)((v + 32768) >> 16); }

static void report(uint8_t n)
{
    printf("drawing %u: %08lX at %d %d heading %d\n", n, (unsigned long)gfx_checksum(),
           whole(turtle_x()), whole(turtle_y()), whole(turtle_heading()));
}

static void drawing(uint8_t n)
{
    int16_t i;
    turtle_clearscreen();
    turtle_setmode(TURTLE_WRAP);
    turtle_setpenmode(PM_PAINT);
    turtle_setcolor(1);
    switch (n) {
    case 0: /* a star, and a circle of 360 small steps: it closes */
        for (i = 0; i < 5; i++) {
            turtle_forward(FIX16(100));
            turtle_right(FIX16(144));
        }
        turtle_setcolor(7);
        for (i = 0; i < 360; i++) {
            turtle_forward(FIX16(1));
            turtle_right(FIX16(1));
        }
        break;
    case 1: /* a spiral, turning by fractions too */
        for (i = 1; i <= 120; i++) {
            turtle_setcolor((uint8_t)(i & 15));
            turtle_forward(FIX16(i) / 2);
            turtle_right(FIX16(89) + FIX16(1) / 3);
        }
        break;
    case 2: /* WRAP: lines across every edge */
        turtle_setheading(FIX16(30));
        for (i = 0; i < 8; i++) {
            turtle_setcolor((uint8_t)(32 + i));
            turtle_forward(FIX16(400));
            turtle_right(FIX16(97));
        }
        break;
    case 3: /* WINDOW: off the screen and back, clipped; FENCE refuses */
        turtle_setmode(TURTLE_WINDOW);
        turtle_setcolor(5);
        turtle_setheading(FIX16(60));
        turtle_forward(FIX16(500));
        turtle_right(FIX16(170));
        turtle_forward(FIX16(700));
        turtle_setmode(TURTLE_FENCE);
        turtle_home();
        printf("fence: %s\n", turtle_forward(FIX16(300)) ? "moved" : "refused");
        break;
    case 4: /* the pen: PENREVERSE twice leaves nothing; PENERASE */
        turtle_setcolor(9);
        turtle_forward(FIX16(60));
        turtle_setpenmode(PM_REVERSE);
        for (i = 0; i < 8; i++) {
            turtle_forward(FIX16(50));
            turtle_right(FIX16(135));
        }
        for (i = 0; i < 8; i++) {
            turtle_forward(FIX16(50));
            turtle_right(FIX16(135));
        }
        turtle_setpenmode(PM_ERASE);
        turtle_right(FIX16(180));
        turtle_forward(FIX16(30));
        turtle_pen(false);
        turtle_setxy(FIX16(-100), FIX16(50));
        break;
    case 5: /* 640x480: a flower */
        gfx_set_mode(GFX_HIRES);
        turtle_screen_size();
        turtle_clearscreen();
        for (i = 0; i < 36; i++) {
            turtle_setcolor((uint8_t)(240 + (i & 3)));
            turtle_forward(FIX16(150));
            turtle_right(FIX16(170));
        }
        break;
    }
}

static void drawings(void)
{
    gfx_set_mode(GFX_LORES);
    turtle_init();
    for (uint8_t n = 0; n < N_DRAWINGS; n++) {
        drawing(n);
        report(n);
    }
    gfx_set_mode(GFX_LORES);
    turtle_screen_size();
}

#endif
