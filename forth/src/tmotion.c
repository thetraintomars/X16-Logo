/* tmotion.c — X16 Forth's turtles that move by themselves, in bank 16 (SYS16_BANK) with the
   sprite words and x16-kit/sprite's motion (Tim, 2026-12-29: with
   trails; one edge mode for moving turtles and sprites). sys11.c passes
   these words on to bank 13 (turtle13.c), which sets and reads the
   motion here (tm_set, tm_get):

     SETSPEED ( n -- )        n steps a second along the heading (turning
                              turns the motion too; negative: backwards)
     SETVELOCITY ( vx vy -- ) vx steps a second right and vy up, whatever
                              the heading (space games)
     SPEED ( -- n ), VELOCITY ( -- vx vy )  (0 when still)
     SETTRAIL ( n -- )        what a moving turtle leaves with its pen
                              down: 0 a line (to start with), 1-255 a dot
                              every n frames, so the gaps show its speed
   0 SETSPEED or 0 0 SETVELOCITY stops the turtle.

   The model, as X16 Logo's. Turtle n moves as slot n - 1 of the sprite
   motion (sprite n): its position there is its sprite's top left pixel
   (16.16), the turtle's place less 8 each way, y down. The engine's hooks
   (turtle_config.h) keep the two in step for a moving turtle: before it
   reads or changes the position (PULL: from the slot), after it changes
   it (PUSH: to the slot), after the pen or colour changes (NOTE) and
   after a turn (TURNED: SETSPEED's motion turns too). With its pen down
   the task notes a moving turtle's trail as due (sprite_config.h's hook),
   and tm_trails draws it, a line from where it was last drawn to where
   the turtle is (unwrapped across WRAP's edges by the motion's wrap
   notes), at the start of each turtle word, before each prompt, and
   while MS and KEY wait. The edges are the sprites' too, whole-sprite:
   a moving turtle stops (FENCE) with its sprite still on the screen. */
#pragma clang section text = ".bank16.text" rodata = ".bank16.rodata"

#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"
#include "gfx.h"
#include "sprite.h"
#include "sprite_motion.h"
#include "turtle.h"
#include "turtle_sprite.h"
#include "vsync.h"

#define BANK16_DATA __attribute__((section(".bank16.data.tmotion")))
#define FM_PEN 0x04 /* the motion's flags, the program's bits: pen down */
#define FM_DUE 0x10 /*   a trail is due (the task sets it) */
#define FM_XOR 0x40 /*   PENREVERSE */
#define FIX(n) ((fix16)(n) * 65536L)

/* resident: the hooks in bank 11 and the trail checks test these */
uint32_t forth_moving, forth_follow; /* bit n - 1: turtle n moving; by SETSPEED */
uint8_t forth_tm_cur; /* the current turtle's bits: 1 moving, 2 by SETSPEED (the hooks test it) */
volatile uint8_t forth_trail_any;    /* a trail is due (the task sets it) */
/* SETTRAIL's dots (sprite_config.h's hook, the task's: resident): every
   forth_dotn[i] frames (0: a line), counted in forth_dotc[i]; the dots'
   ring, written at its head by the task and read at its tail here */
uint8_t forth_dotn[TURTLE_COUNT], forth_dotc[TURTLE_COUNT];
uint8_t forth_rb_n[32], forth_rb_xl[32], forth_rb_xh[32], forth_rb_yl[32], forth_rb_yh[32];
volatile uint8_t forth_ring_head, forth_ring_tail;

/* the velocity as set, steps a second, and SETSPEED's (resident: bank
   16 had no room) */
static fix16 set_v[TURTLE_COUNT][2];
static fix16 set_s[TURTLE_COUNT];
static int16_t tr_x[TURTLE_COUNT], tr_y[TURTLE_COUNT]; /* the trail drawn to here (resident) */
static uint8_t tr_c[TURTLE_COUNT];   /* its colour */

/* the turtle's pixel (turtle_px, turtle_py: bank 11's), and its slot's
   top left in 16.16 */
static int16_t hw(void) { return (int16_t)(gfx_width() / 2); }
static int16_t hh(void) { return (int16_t)(gfx_height() / 2); }
static int16_t pix_x(fix16 x) { return (int16_t)((x + 0x8000) >> 16) + hw(); }
static int16_t pix_y(fix16 y) { return hh() - (int16_t)((y + 0x8000) >> 16); }
static uint8_t cur(void) { return (uint8_t)(turtle_num - 1); }
static uint32_t bit(uint8_t i) { return (uint32_t)1 << i; }

/* forth_tm_cur again, for the current turtle */
__attribute__((noinline)) static void cur_bits(void)
{
    uint32_t b = (uint32_t)1 << (turtle_num - 1);
    forth_tm_cur = (uint8_t)((forth_moving & b ? 1 : 0) | (forth_follow & b ? 2 : 0));
}

/* the trail of slot i, if due, drawn up to where it is now */
__attribute__((noinline)) static void draw_trail(uint8_t i)
{
    if (!(sprite_motion_flags(i, 0, 0) & FM_DUE))
        return;
    uint8_t f = sprite_motion_flags(i, FM_DUE, 0); /* (then where it is) */
    int32_t sx, sy;
    int16_t ux, uy;
    sprite_motion_where(i, &sx, &sy);
    sprite_motion_notes(i, &ux, &uy);
    int16_t x = (int16_t)(((sx + 0x8000) >> 16) + 8), y = (int16_t)(((sy + 0x8000) >> 16) + 8);
    gfx_xor = f & FM_XOR ? GFX_XOR_TAIL : 0;
    b7_turtle_trail_line(tr_x[i], tr_y[i], (int16_t)(x + ux), (int16_t)(y + uy), tr_c[i]);
    gfx_xor = 0;
    tr_x[i] = x;
    tr_y[i] = y;
}

/* the current turtle from its slot: the trail first, then its place; a
   turtle an edge stopped isn't moving any more */
__attribute__((noinline)) static void from_slot(void)
{
    uint8_t i = cur();
    int32_t sx, sy;
    draw_trail(i);
    sprite_motion_where(i, &sx, &sy);
    turtle_cur.x = sx - FIX(hw() - 8);
    turtle_cur.y = FIX(hh() - 8) - sy;
    if (!(sprite_motion_flags(i, 0, 0) & SM_MOVING)) {
        forth_moving &= ~bit(i);
        forth_follow &= ~bit(i);
        forth_tm_cur = 0;
    }
}

/* the current turtle's pen, colour and pen mode into its slot */
__attribute__((noinline)) static void note(void)
{
    uint8_t i = cur();
    sprite_motion_flags(i, FM_PEN | FM_XOR | FM_DUE,
                        (uint8_t)((turtle_cur.pen ? FM_PEN : 0) | (turtle_cur.pmode == PM_REVERSE ? FM_XOR : 0)));
    tr_c[i] = turtle_ink();
}

/* the current turtle's place into its slot, the trail starting there */
__attribute__((noinline)) static void to_slot(void)
{
    uint8_t i = cur();
    int16_t ux, uy;
    sprite_motion_place(i, turtle_cur.x + FIX(hw() - 8), FIX(hh() - 8) - turtle_cur.y);
    sprite_motion_notes(i, &ux, &uy); /* (taken: they start again) */
    sprite_motion_flags(i, FM_DUE, 0);
    tr_x[i] = pix_x(turtle_cur.x);
    tr_y[i] = pix_y(turtle_cur.y);
}

/* steps a second -> 8.16 a frame (/ 60, rounded), y down */
__attribute__((noinline)) static int32_t per_frame(fix16 v) { return (v + (v >= 0 ? 30 : -30)) / 60; }

/* the current turtle's velocity: (vx, vy) steps a second; follow: from
   SETSPEED (turning turns it); zero stops it */
static void set_motion(fix16 vx, fix16 vy, bool follow)
{
    uint8_t i = cur();
    sprites_start();
    if (!(forth_moving & bit(i))) { /* starting: its slot where it is */
        sprite_motion_size(i, 16, 16);
        note();
        to_slot();
    }
    set_v[i][0] = vx;
    set_v[i][1] = vy;
    int32_t fx = per_frame(vx), fy = -per_frame(vy);
    sprite_motion_velocity(i, fx, fy);
    if (fx || fy) {
        forth_moving |= bit(i);
        if (follow)
            forth_follow |= bit(i);
        else
            forth_follow &= ~bit(i);
        vs_install(); /* the task (once; later calls return) */
    } else {
        from_slot(); /* where it stopped */
        forth_moving &= ~bit(i);
        forth_follow &= ~bit(i);
    }
    cur_bits();
}

/* the trails due, every moving turtle's */
BANKED_ENTRY void tm_trails(void)
{
    forth_trail_any = 0;
    for (uint8_t i = 0; i < TURTLE_COUNT; i++)
        if (forth_moving & bit(i))
            draw_trail(i);
    /* the dots, from the ring's tail (ours) up to its head (the task's) */
    for (uint8_t t = forth_ring_tail; t != forth_ring_head; t = (uint8_t)((t + 1) & 31)) {
        uint8_t i = forth_rb_n[t];
        int16_t x = (int16_t)(forth_rb_xl[t] | forth_rb_xh[t] << 8);
        int16_t y = (int16_t)(forth_rb_yl[t] | forth_rb_yh[t] << 8);
        if (x >= 0 && y >= 0 && x < (int16_t)gfx_width() && y < (int16_t)gfx_height()) {
            gfx_xor = sprite_motion_flags(i, 0, 0) & FM_XOR ? GFX_XOR_TAIL : 0;
            gfx_plot(x, y, tr_c[i]);
            gfx_xor = 0;
        }
        forth_ring_tail = (uint8_t)((t + 1) & 31);
    }
}

/* the engine's hooks (turtle_config.h), for the current turtle */
BANKED_ENTRY void tm_op(uint8_t op)
{
    switch (op) {
    case TM_PULL:
        from_slot();
        break;
    case TM_PUSH:
        to_slot();
        break;
    case TM_NOTE:
        from_slot(); /* (the trail so far with the pen as it was) */
        note();
        to_slot();
        break;
    case TM_TURNED: /* SETSPEED's motion turns with the turtle */
        b11_turtle_aim_xy(set_s[cur()]);
        set_motion(turtle_xy[0], turtle_xy[1], true);
        break;
    case TM_EDGE: /* WRAP WINDOW FENCE: the motion's too */
        sprite_edge(turtle_mode_now);
        break;
    case TM_STOPALL: /* a new screen size: every turtle still */
        for (uint8_t i = 0; i < TURTLE_COUNT; i++)
            if (forth_moving & bit(i))
                sprite_motion_velocity(i, 0, 0);
        forth_moving = forth_follow = 0;
        forth_tm_cur = 0;
        break;
    case TM_CURRENT: /* another turtle told: where it is, its bits */
        cur_bits();
        if (forth_tm_cur & 1)
            from_slot();
        break;
    }
}

/* the moving words' way in (turtle13.c, bank 13, through main.c's
   stubs): the current turtle's velocity (vx, vy steps a second; follow:
   SETSPEED's, at speed s); and what was set: 0 vx, 1 vy, 2 SETSPEED's s */
BANKED_ENTRY void tm_set(fix16 vx, fix16 vy, fix16 s, bool follow)
{
    if (follow)
        set_s[cur()] = s;
    set_motion(vx, vy, follow);
}

BANKED_ENTRY fix16 tm_get(uint8_t k) { return k == 2 ? set_s[cur()] : set_v[cur()][k]; }
