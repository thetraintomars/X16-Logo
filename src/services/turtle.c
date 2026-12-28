/* turtle.c — Logo's side of the turtle (services/turtle.h): the hooks
   x16-kit/turtle's engine calls (src/turtle_config.h), in code bank
   BANK_TURTLE with it: turtles that move by themselves (the motion
   table), the turtle's sprite, FILLED's points, UCBLogo's graphics
   shown on the first move, and several turtles' positions. The engine
   itself (the moves, the edge and pen modes, the trigonometry) is the
   kit's (2026-12-28; it was this file). */
#if defined(HAL_X16)
#pragma clang section text = ".bank4.text" rodata = ".bank4.rodata"
#endif

#include "services/turtle.h"
#include "hal/hal.h"
#include "core/bank.h"
#include "core/divide.h"
#include "core/heap.h"
#include "core/stack.h"
#include "services/motion.h"
#include "services/tiles.h"

#define tx    turtle_cur.x
#define ty    turtle_cur.y
#define th    turtle_cur.h
#define pen   turtle_cur.pen
#define shown turtle_cur.shown
#define pmode turtle_cur.pmode

/* UCBLogo starts in TEXTSCREEN; using the turtle shows the graphics
   (TURTLE_ON_DRAW) */
void logo_show_graphics(void)
{
    if (screen_get() == SCREEN_TEXT)
        screen_set(SCREEN_SPLIT);
}

/* ---- moving turtles (Step 9; services/motion.h) --------------------- */

#define MBIT ((uint32_t)1 << (turtle_num - 1))
#define CUR ((uint8_t)(turtle_num - 1))

/* motion_pull, motion_push and motion_note keep a moving turtle in step
   with the motion table: pull its position before tx, ty are used;
   push it after the engine moved it (and start its trail there); note
   its pen, colour and shown when they change. Each returns at once for
   a turtle that isn't moving (unless forced: services/motion.c starts
   one moving with turtle_motion_push(true), through far.c). The kit's
   engine calls them as TURTLE_PULL, TURTLE_PUSH, TURTLE_NOTE. */

/* fix16 and the table's fields are both 4 bytes, low first, and x, y
   follow each other in both: one copy moves the pair */
__attribute__((noinline)) void motion_pull(void)
{
    if (!(motion_mask & MBIT))
        return;
    mt_xfer(CUR, MT_X0, 8, (uint8_t *)&turtle_cur.x, MT_READ);
    if (!(mt_get(MT_FLAGS, CUR) & MF_MOVING))
        motion_mask &= ~MBIT;   /* the task stopped it at an edge */
}

BANKED_ENTRY void turtle_motion_push_impl(bool force)
{
    if (!force && !(motion_mask & MBIT))
        return;
    uint8_t i = CUR;
    mt_xfer(i, MT_X0, 8, (uint8_t *)&turtle_cur.x, MT_WRITE);
    mt_xfer(i, MT_UXL, 5, 0, MT_ZERO);   /* no wrap, no line due */
    int16_t l[2] = {(int16_t)(gfx_width() / 2 + ((turtle_cur.x + 32768) >> 16)),
                    (int16_t)(gfx_height() / 2 - ((turtle_cur.y + 32768) >> 16))};
    mt_xfer(i, MT_LXL, 4, (uint8_t *)l, MT_WRITE);   /* the trail starts here */
    motion_note(true);
}

__attribute__((noinline)) void motion_note(bool force)
{
    if (!force && !(motion_mask & MBIT))
        return;
    uint8_t i = CUR;
    mt_set(MT_COLOR, i, turtle_ink());
    mt_flags(i, MF_SHOWN | MF_PEN | MF_XOR,
             (uint8_t)((shown ? MF_SHOWN : 0) | (pen ? MF_PEN : 0) |
                       (pmode == PM_REVERSE ? MF_XOR : 0)));
}

/* The heading changed (TURTLE_TURNED): a turtle moving by SETSPEED
   turns its motion too (one moving by SETVELOCITY keeps its course). The
   trail so far is drawn first, so its line ends where the turn is. */
__attribute__((noinline)) void motion_aim(void)
{
    if (!(motion_mask & MBIT))
        return;
    uint8_t i = (uint8_t)(turtle_num - 1);
    if (!(mt_get(MT_FLAGS, i) & MF_FOLLOW))
        return;
    motion_drain();
    fix16 s;
    mt_xfer(i, MT_SPD0, 4, (uint8_t *)&s, MT_READ);
    turtle_aim_xy(s);
    motion_set(i, sc_xy[0], sc_xy[1], true);
}

/* the current turtle's sprite (TURTLE_PLACE): its place and image. The
   turtle has an image every 10 degrees, the triangle every 20, and a
   PUTSH shape one (it doesn't turn). Nothing for a hidden turtle
   (turtle_show hides the sprite): moves stay as fast as with one
   turtle. */
__attribute__((noinline)) void place_sprite(void)
{
    if (!shown)
        return;
    motion_pull();
    /* th is in [0, 360), so k is 0..36, and 36 is 0 again (a compare,
       not a remainder) */
    uint8_t k = (uint8_t)udiv32((uint32_t)(th + FIX16(5)), FIX16(10));
    if (k == SPR_HEADINGS)
        k = 0;
    uint8_t s = turtle_cur.shape;
    if (s == SHAPE_TRIANGLE) {
        k = (uint8_t)((k + 1) >> 1);   /* nearest 20 degrees */
        if (k == SPR_TRI_HEADINGS)
            k = 0;
        k += SPR_IMG_TRIANGLE;
    } else if (s) {
        k = (uint8_t)(SPR_IMG_SHAPE - 1 + s);
    }
    spr_set(turtle_num, turtle_px(tx), turtle_py(ty), k, true);
}

void turtle_hide_sprite(void) { spr_set(turtle_num, 0, 0, 0, false); }   /* TURTLE_HIDE */

/* SETSH: the current turtle's shape (0..SPR_SHAPES, SHAPE_TRIANGLE) */
void turtle_setshape(uint8_t s)
{
    turtle_cur.shape = s;
    place_sprite();
}

/* FILLED (lib/LOGOLIB/FILLED.LG): between .POLYSTART and .POLYEND the
   turtle notes the pixel of every place it moves to, pen up or down, as
   UCBLogo does (TURTLE_ON_POINT); .POLYEND (prims/fill.c) fills that
   polygon. The pixels are before wrapping (poly_ox, poly_oy: the kit's
   TURTLE_WOX, TURTLE_WOY), so a shape that crosses the edge in WRAP mode
   stays one shape (drawn clipped). The REPL turns recording off at the
   prompt (an error or STOP inside FILLED leaves it on). */
bool poly_on;           /* recording */
bool poly_over;         /* more than POLY_MAX points: .POLYEND says so */
uint16_t poly_n;        /* points so far */
obj poly_pts = NIL;     /* x y x y ..., newest first (GC root, eval.c) */
int16_t poly_ox, poly_oy;   /* pixels WRAP has moved the turtle by since
                               .POLYSTART, to undo */

void poly_note(int16_t x, int16_t y)
{
    if (poly_n >= POLY_MAX) {
        poly_over = true;
        return;
    }
    ++poly_n;
    poly_pts = cons(mkfix(y), poly_pts);   /* poly_pts is a root: GC-safe */
    poly_pts = cons(mkfix(x), poly_pts);
}

/* the start-up's part (TURTLE_ON_INIT): the sprites' images, and the
   motion table cleared */
void logo_turtle_init(void)
{
    spr_load_images(BANK_SPRITES);
    /* bank 5's images are in VRAM now: its RAM up to the motion code is
       the motion table's (services/motion.h). Clear all of it (motion
       table, sprite places, handlers) before the interrupt could read
       it: the image bytes left there would read as moving turtles. */
    for (uint16_t at = 0; at < TS_END; at += 128)   /* (tiles.h: the tiles' copy last) */
        mt_xfer(0xFF, at, 128, 0, MT_ZERO);
    mt_ready = true;
}

/* TOWARDS, DISTANCE (far.c turtle_pos_of): turtle n's position (n 0:
   the first told turtle). Turtle n is made current for a moment, so a
   moving one's position comes from the motion table (motion_pull). */
BANKED_ENTRY void turtle_pos_of_impl(uint8_t n, fix16 *x, fix16 *y)
{
    uint8_t was = turtle_num;
    if (!n)
        n = told[0];
    if (n != was)
        turtle_select(n);
    *x = turtle_x();   /* (the kit's: the pair in sc_xy) */
    *y = sc_xy[1];
    if (n != was)
        turtle_select(was);
}

/* the turtle's pixel and pen colour (FILL, LABEL: prims/fill.c, through
   far.c); false if the pixel is off the screen */
BANKED_ENTRY bool turtle_where_impl(int16_t *x, int16_t *y, uint8_t *pc)
{
    bool on = turtle_on_screen();   /* (the kit's: motion_pull first) */
    *x = turtle_px(tx);
    *y = turtle_py(ty);
    *pc = turtle_cur.color;
    return on;
}
