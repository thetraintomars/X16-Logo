/* move.h — what both sprite's motion host test (test/test_motion.c) and
   its X16 example (example/move.c) do and print: sprites given
   velocities, moved a frame at a time (the task called directly, so the
   frames are counted exactly), at each edge mode; the positions, flags
   and sprites' places printed. Built twice: with the kit's defaults (y
   down, the origin top left, a sprite's place its top left) and with
   MOVE_UP (y up, the origin mid-screen, sprites centred: X16 Logo's
   way); the moves are given and printed in screen pixels, so both
   builds print the same (tests/move.expected). Part of x16-kit (MIT
   licence; see ../README.md). */
#ifndef SPRITE_MOVE_H
#define SPRITE_MOVE_H

#include <stdio.h>

#include "sprite.h"
#include "sprite_motion.h"

#if defined(MOVE_UP)
#define OX 160
#define OY 120
#else
#define OX 0
#define OY 0
#endif
#define FX(n) ((int32_t)(n) * 65536L)

/* screen pixels (16.16, y down) to the slot's units and back */
static int32_t in_x(int32_t sx) { return sx - FX(OX); }
static int32_t in_y(int32_t sy)
{
#if defined(SPRITE_MOTION_Y_UP)
    return FX(OY) - sy;
#else
    return sy - FX(OY);
#endif
}
static int32_t in_vy(int32_t v)
{
#if defined(SPRITE_MOTION_Y_UP)
    return -v;
#else
    return v;
#endif
}
#define out_x(x) ((x) + FX(OX))
#define out_y(y) in_y(y) /* (its own inverse) */
#define out_vy(v) in_vy(v)

static void hex32(int32_t v) { printf("%04x%04x", (unsigned)((uint32_t)v >> 16), (unsigned)(v & 0xFFFF)); }

/* slot i: where (screen, 16.16), velocity, flags, its sprite's place */
static void say(const char *what, uint8_t i)
{
    int32_t x, y, vx, vy;
    uint8_t a[8];
    sprite_motion_where(i, &x, &y);
    sprite_motion_get_velocity(i, &vx, &vy);
    sprite_get((uint8_t)(SPRITE_MOTION_FIRST + i), a);
    int16_t px = (int16_t)((a[2] | (a[3] & 3) << 8) + SPRITE_MOTION_OFFSET) & 1023;
    int16_t py = (int16_t)((a[4] | (a[5] & 3) << 8) + SPRITE_MOTION_OFFSET) & 1023;
    printf("%s: at ", what);
    hex32(out_x(x));
    printf(",");
    hex32(out_y(y));
    printf(" v ");
    hex32(vx);
    printf(",");
    hex32(out_vy(vy));
    printf(" flags %02x sprite %d,%d\n", sprite_motion_flags(i, 0, 0) & (SM_MOVING | SM_SHOWN | SM_STOPPED | SM_BOUNCED), px, py);
}

/* slot 2 (LIMIT's): x in units, the flags */
static void limit(const char *what)
{
    int32_t x, y;
    sprite_motion_where(2, &x, &y);
    printf("%s: x ", what);
    hex32(x);
    printf(" flags %02x\n", sprite_motion_flags(2, 0, 0) & (SM_MOVING | SM_STOPPED));
}

static void frames(uint8_t n)
{
    while (n--)
        sprite_motion_task();
}

/* slot i shown at screen pixel (x, y) with velocity (vx, vy), 16.16 */
static void start(uint8_t i, int32_t x, int32_t y, int32_t vx, int32_t vy)
{
    sprite_put((uint8_t)(SPRITE_MOTION_FIRST + i), 0, 0, 0, SPR_B6(0, SPR_FRONT, 0),
               SPR_B7(SPR_SIZE16, SPR_SIZE16, 0));
    sprite_motion_flags(i, 0, SM_SHOWN);
    sprite_motion_place(i, in_x(x), in_y(y));
    sprite_motion_velocity(i, vx, in_vy(vy));
}

static void move(void)
{
    sprite_init();
    sprite_motion_init();
    frames(1);
    printf("off: %u\n", sprite_motion_on);
    /* WRAP: across the right and bottom edges, fractions kept */
    sprite_motion_screen(320, 240, OX, OY, SPRITE_MOTION_WRAP);
    start(0, FX(310), FX(230), 0x38000L, 0x25555L);
    say("wrap start", 0);
    frames(3);
    say("wrap 3", 0);
    frames(4);
    say("wrap 7", 0);
    /* and back across the left and top */
    sprite_motion_velocity(0, -0x50000L, in_vy(-0x47777L));
    frames(5);
    say("wrap back 5", 0);
    sprite_motion_velocity(0, 0, 0);
    frames(2);
    say("wrap stopped", 0);
    /* STOP: off the left it stops where it was */
    sprite_motion_screen(320, 240, OX, OY, SPRITE_MOTION_STOP);
    start(1, FX(5), FX(100), -0x15555L, 0x2222L);
    frames(3);
    say("stop 3", 1);
    frames(3);
    say("stop 6", 1);
    /* LIMIT: off the screen it goes on, to 8191 units */
    sprite_motion_screen(320, 240, OX, OY, SPRITE_MOTION_LIMIT);
    start(2, FX(8000 + OX), FX(100), FX(100), 0); /* x: 8000 units */
    frames(1);
    limit("limit 1");
    frames(2);
    limit("limit 3");
    /* BOUNCE: off the right, then the top; heading back in already: on */
    sprite_motion_screen(320, 240, OX, OY, SPRITE_MOTION_BOUNCE_MODE);
    start(3, FX(300), FX(10), 0x60000L, -0x35555L);
    frames(4);
    say("bounce 4", 3);
    sprite_motion_flags(3, SM_BOUNCED, 0);
    frames(4);
    say("bounce 8", 3);
    start(4, FX(-20), FX(120), 0x40000L, 0);
    frames(2);
    say("coming in", 4);
    /* every slot one frame on together; a hidden one moves, unplaced */
    sprite_motion_velocity(3, 0x10000L, 0);
    sprite_motion_flags(4, SM_SHOWN, 0);
    frames(1);
    say("together 3", 3);
    say("hidden 4", 4);
#if defined(SPRITE_MOTION_SIZED)
    /* sized slots (MOVE_SIZED): the whole sprite stays on, or wraps whole */
    sprite_motion_screen(320, 240, OX, OY, SPRITE_MOTION_STOP);
    sprite_motion_size(5, 16, 16);
    start(5, FX(300), FX(50), 0x20000L, 0);
    frames(2);
    say("sized stop 2", 5);
    frames(2);
    say("sized stop 4", 5);
    sprite_motion_screen(320, 240, OX, OY, SPRITE_MOTION_BOUNCE_MODE);
    sprite_motion_size(6, 32, 8);
    start(6, FX(100), FX(228), 0x10000L, 0x30000L);
    frames(2);
    say("sized bounce 2", 6);
    sprite_motion_screen(320, 240, OX, OY, SPRITE_MOTION_WRAP);
    sprite_motion_size(7, 16, 16);
    start(7, FX(-10), FX(225), -0x30000L, 0x30000L);
    frames(2);
    say("sized wrap 2", 7);
    frames(3);
    say("sized wrap 5", 7);
#endif
    sprite_shutdown();
}

#endif
