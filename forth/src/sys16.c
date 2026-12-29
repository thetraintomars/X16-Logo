/* sys16.c — the Forth prototype's sprite words, in bank 16 (forth.h
   SYS16_BANK, with x16-kit/gfx's 640x480) with x16-kit/sprite's motion
   (sprite_config.h: its C, table and 60 Hz task here too): f_x16's
   numbers from XS_FIRST (fsys.h). Sprites by number, n 0-127 (0 is the
   mouse pointer's, 1 the turtle's once a turtle word has run); places
   are the sprite's top-left pixel; numbers whole, on the stack:

     SPRITE-LOAD ( addr u -- image )  u bytes of images from data space
          into VRAM (16 KB for them: 64 16x16 images of 256 colours);
          image is where (a VRAM address / 32), for SPRITE and
          SPRITE-IMAGE; an image of w x h pixels is w*h bytes (256
          colours) or half that (16)
     SPRITE-RESET ( -- )  every sprite but the turtle's hidden and still,
          the images' VRAM given back
     SPRITE ( image w h n -- )  sprite n shows image, w x h pixels (8,
          16, 32 or 64 each way), 256 colours, in front, unflipped, palette
          offset 0, no collision mask; where it was
     SPRITE-IMAGE ( image n -- ), SPRITE-BPP ( 4|8 n -- ),
     SPRITE-SIZE ( w h n -- ), SPRITE-DEPTH ( 0-3 n -- ) (0 hidden, 1
          behind both layers, 2 between, 3 in front), SPRITE-SHOW
          SPRITE-HIDE ( n -- ) (depth 3, 0), SPRITE-FLIP ( 0-3 n -- ) (1
          left to right, 2 upside down), SPRITE-PALETTE ( 0-15 n -- ),
          SPRITE-MASK ( 0-15 n -- )  one thing about it
     SPRITE-AT ( x y n -- ), SPRITE-POS ( n -- x y )  its place
     SPRITE-HITS ( -- mask )  the collision masks VERA saw meet (their
          pixels overlapping) since last asked
     SPRITE-OVERLAP? ( a b -- flag )  two shown sprites' boxes overlap
     SPRITE-HIT ( n -- m )  the first sprite (1-127) whose box overlaps
          n's, 0 if none
     SPRITE-VELOCITY ( vx vy n -- )  sprites 1-32 move by themselves, vx
          pixels a second right and vy down (up to 7620); 0 0 stops it
     SPRITE-VELOCITY@ ( n -- vx vy )
     SPRITE-WRAP SPRITE-WINDOW SPRITE-FENCE SPRITE-BOUNCE ( -- )  what
          moving sprites do at the screen's edges (all of them): on at
          the other side once wholly off; anywhere (they stop past 8191);
          stop with the whole sprite still on; bounce off (the whole
          sprite stays on). WRAP to start with
     SPRITE-STOPPED? ( n -- flag )  an edge stopped it (FENCE, WINDOW)
     SPRITE-BOUNCED? ( n -- flag )  it bounced since last asked

   Bank 16 has these, with the motion; those that don't move sprites
   are bank 9's (sprite9.c), which sys_dispatch16 passes on to once the
   sprites are on (bank 13, where they were first, had no room for them all).

   The first sprite word turns the sprites on (every one off, but the
   turtle's if a turtle word ran first); motion and SPRITE-HITS install
   the 60 Hz tasks (vstasks.s). Compiled code reaches these through
   f_x16, the interpreter through main.c's sys16_far. */
#pragma clang section text = ".bank16.text" rodata = ".bank16.rodata"

#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"
#include "gfx.h"
#include "sprite.h"
#include "sprite_motion.h"
#include "turtle.h"
#include "vsync.h"

uint8_t sprites_up; /* resident, as all sys*.c data: x16-kit/sprite on */
/* in bank 16 itself, not resident: the words' own start done; the edge
   mode (SPRITE_MOTION_WRAP ...) */
#define BANK16_DATA __attribute__((section(".bank16.data.sys16")))
static BANK16_DATA uint8_t words_up;
static BANK16_DATA uint8_t edge_mode;

/* the screen the moving sprites see: 320x240 in LORES, else 640x480
   (HIRES, and the text screen's 80 x 60 characters) */
static void screen(void)
{
    bool lo = gfx_on && gfx_m == GFX_LORES;
    sprite_motion_screen(lo ? 320 : 640, lo ? 240 : 480, 0, 0, edge_mode);
}

/* the edge mode, for moving sprites and turtles (WRAP WINDOW FENCE, the
   turtle's, set it too: tmotion.c) */
void sprite_edge(uint8_t mode)
{
    if (!words_up)
        return;
    edge_mode = mode;
    screen();
}

/* the screen mode changed (sys6.c, through main.c's b16_sprite_resize) */
BANKED_ENTRY void sprite_resize(void)
{
    if (words_up)
        screen();
}

void sprites_start(void)
{
    if (words_up)
        return;
    if (!sprites_up) {
        sprite_init();
        sprites_up = 1;
    }
    sprite_motion_init();
    for (uint8_t i = 0; i < SPRITE_MOTION_N; i++)
        sprite_motion_flags(i, 0, SM_SHOWN); /* the task places them */
    if (turtle_on)
        edge_mode = turtle_mode_now; /* one edge mode: the turtle's so far */
    screen();
    words_up = 1;
}

__attribute__((noinline)) static uint8_t pop_n(uint8_t hi)
{
    uint16_t n = pop();
    if (n > hi)
        f_abort(ERR_RANGE);
    return (uint8_t)n;
}

/* a size in pixels as VERA's code: 8 16 32 64 -> 0 1 2 3 */
__attribute__((noinline)) static uint8_t size_code(uint16_t px)
{
    for (uint8_t c = 0; c < 4; c++)
        if (px == (uint16_t)(8u << c))
            return c;
    f_abort(ERR_RANGE);
    return 0;
}

/* a moving sprite's number, 1-32, as its slot */
__attribute__((noinline)) static uint8_t slot(uint8_t n)
{
    if (n < SPRITE_MOTION_FIRST || n >= SPRITE_MOTION_FIRST + SPRITE_MOTION_N)
        f_abort(ERR_RANGE);
    return (uint8_t)(n - SPRITE_MOTION_FIRST);
}

/* sprite n's size into its slot, if it has one (the edges' tests) */
static bool moving_kind(uint8_t n);
__attribute__((noinline)) static void note_size(uint8_t n)
{
    if (moving_kind(n)) {
        uint8_t a[8];
        sprite_get(n, a);
        sprite_motion_size((uint8_t)(n - SPRITE_MOTION_FIRST), (uint8_t)(8 << ((a[7] >> 4) & 3)),
                           (uint8_t)(8 << ((a[7] >> 6) & 3)));
    }
}

/* 10 bits, signed */
static int16_t signed10(uint16_t v) { return SPR_SIGNED(v); }

/* pixels a second <-> 8.16 a frame: v * 65536 / 60 (v * 279620 / 256,
   within 1/256 of a step a frame), and back (f * 60 / 65536, rounded):
   by shifts, not 32-bit division (which costs this bank's room) */
#define V_LIMIT 7620
__attribute__((noinline)) static int32_t per_frame(int16_t v) { return ((int32_t)v * 279620L) >> 8; }
__attribute__((noinline)) static int16_t per_second(int32_t f)
{
    int32_t s = f * 64 - f * 4 + 32768L;
    return (int16_t)(s >> 16);
}

__attribute__((noinline)) static int16_t pop_v(void)
{
    int16_t v = (int16_t)pop();
    if (v > V_LIMIT || v < -V_LIMIT)
        f_abort(ERR_RANGE);
    return v;
}

static void tasks_on(void) { vs_install(); /* (once; later calls return) */ }

__attribute__((noinline)) static void push_flag(bool f) { push(f ? 0xFFFF : 0); }

/* x, y as VERA has them: 10 bits each, signed */
static int16_t attr_x(const uint8_t *a) { return signed10((uint16_t)(a[2] | (a[3] & 3) << 8)); }
static int16_t attr_y(const uint8_t *a) { return signed10((uint16_t)(a[4] | (a[5] & 3) << 8)); }

static bool moving_kind(uint8_t n) { return n >= SPRITE_MOTION_FIRST && n < SPRITE_MOTION_FIRST + SPRITE_MOTION_N; }

BANKED_ENTRY void sys_dispatch16(uint8_t id)
{
    uint8_t a[8];
    sprites_start();
    if (id >= X_SPRWRAP && id <= X_SPRBOUNCE) {
        edge_mode = (uint8_t)(SPRITE_MOTION_WRAP + (id - X_SPRWRAP));
        screen();
        return;
    }
    if (id == X_SPRRESET) {
        words_up = 0;
        forth_moving = forth_follow = 0; /* the moving turtles too */
        sprites_start(); /* every slot still, the screen again */
        for (uint8_t n = turtle_on ? 33 : 1; n < SPRITES; n++)
            sprite_depth(n, SPR_OFF); /* (sprites 1-32 are the turtles') */
        sprite_alloc_reset();
        return;
    }
    if (id < X_SPRITE || (id >= X_SPRIMAGE && id <= X_SPRBPP) || (id >= X_SPRPOS && id <= X_SPRHIT)) {
        sys9s_far(id); /* the words that don't move sprites: bank 9 (sprite9.c) */
        return;
    }
    /* the rest take a sprite's number, on top */
    uint8_t n = pop_n(SPRITES - 1);
    switch (id) {
    case X_SPRITE:
    case X_SPRSIZE: {
        uint8_t h = size_code(pop()), w = size_code(pop());
        if (id == X_SPRITE) {
            uint16_t image = pop();
            sprite_get(n, a); /* where it is stays */
            sprite_put(n, (uint16_t)((image & 0x0FFF) | SPR_8BPP), attr_x(a), attr_y(a),
                       SPR_B6(0, SPR_FRONT, 0), SPR_B7(w, h, 0));
        } else {
            sprite_size(n, w, h);
        }
        note_size(n);
        break;
    }
    case X_SPRAT: {
        int16_t y = (int16_t)pop(), x = (int16_t)pop();
        if (moving_kind(n))
            sprite_motion_place(slot(n), SPRITE_MOTION_FIX(x), SPRITE_MOTION_FIX(y)); /* (places it) */
        else
            sprite_move(n, x, y);
        break;
    }
    case X_SPRVELOCITY: {
        int16_t vy = pop_v(), vx = pop_v();
        sprite_motion_velocity(slot(n), per_frame(vx), per_frame(vy));
        if (vx || vy)
            tasks_on();
        break;
    }
    case X_SPRVELOCITYF: {
        int32_t v[2];
        sprite_motion_get_velocity(slot(n), &v[0], &v[1]);
        push((uint16_t)per_second(v[0]));
        push((uint16_t)per_second(v[1]));
        break;
    }
    case X_SPRSTOPPEDQ:
        push_flag(sprite_motion_flags(slot(n), 0, 0) & SM_STOPPED);
        break;
    case X_SPRBOUNCEDQ: { /* (taken) */
        uint8_t i = slot(n);
        __asm__ volatile("sei" ::: "memory"); /* (no bounce lost between) */
        bool b = sprite_motion_flags(i, 0, 0) & SM_BOUNCED;
        sprite_motion_flags(i, SM_BOUNCED, 0);
        __asm__ volatile("cli" ::: "memory");
        push_flag(b);
        break;
    }
    }
}
