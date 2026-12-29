/* sys11.c — the Forth prototype's turtle words, in bank 11 (forth.h
   SYS11_BANK) with x16-kit/turtle's engine (turtle_config.h): f_x16's
   numbers from X11_FIRST (fsys.h). Logo's names, whole steps and
   degrees on the stack (Tim, 2026-12-28; the engine keeps its 16.16
   fractions inside, so many small moves add up as in Logo), one turtle
   (sprite 1):

     FORWARD FD BACK BK RIGHT RT LEFT LT ( n -- ), HOME,
     SETXY ( x y -- ), SETX SETY ( n -- ), SETHEADING SETH ( n -- ),
     XCOR YCOR HEADING ( -- n ), POS ( -- x y ),
     PENUP PU PENDOWN PD, PENDOWN? ( -- flag ), SETPENCOLOR SETPC
     ( colour -- ), PENCOLOR ( -- colour ), PENPAINT PENERASE PENREVERSE,
     SHOWTURTLE ST HIDETURTLE HT, SHOWN? ( -- flag ), CLEARSCREEN CS,
     WRAP WINDOW FENCE, TOWARDS ( x y -- heading ), DISTANCE ( x y -- n ),
     FLOOD (Logo's FILL: x16-kit/gfx's flood fill from the turtle's pixel
     in its pen colour; FILL is Forth's Core word, which fills memory),
     SETSHAPE SETSH ( s -- ) (0 the turtle, 1-32 the program's shapes,
     33 the triangle), SHAPE ( -- s ), PUTSH GETSH ( addr s -- ) (shape s,
     1-32: 16 rows of 16 colour numbers, 256 bytes in data space, 0
     transparent; Logo's PUTSH and GETSH take and give lists)

   The first turtle word starts the turtle: 320x240 graphics if they
   aren't on (LORES), the sprites and their images (bank 12), the turtle
   at home, shown; the screen is not cleared. A move that FENCE (or the
   limit, 8191 steps) refuses is the error "Turtle out of bounds".
   Compiled code reaches these through f_x16, the interpreter through
   main.c's sys11_far. */
#pragma clang section text = ".bank11.text" rodata = ".bank11.rodata"

#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"
#include "gfx.h"
#include "turtle.h"
#include "turtle_sprite.h"

uint8_t turtle_on; /* resident, as all sys*.c data */

/* the turtle's sprite (TURTLE_PLACE) */
void forth_turtle_place(void)
{
    if (turtle_cur.shown)
        spr_set(1, turtle_px(turtle_cur.x), turtle_py(turtle_cur.y), spr_turtle_image(), true);
}

/* the first turtle word: graphics, sprites, the turtle at home (its
   state starts so: pen down in colour 1, shown, WRAP) */
static void start(void)
{
    if (turtle_on)
        return;
    if (!gfx_on)
        sys6_far(X_LORES);
    if (!sprites_up) { /* (the sprite words may have started them: theirs stay) */
        spr_init();
        sprites_up = 1;
    }
    spr_load_images(IMAGES_BANK);
    turtle_screen_size();
    turtle_on = 1;
    forth_turtle_place();
}

/* the screen mode changed (sys6.c, through main.c's b11_turtle_resize):
   the turtle home at the new size, as Logo's SETRES has it */
BANKED_ENTRY void turtle_resize(void)
{
    turtle_screen_size();
    turtle_cur.x = turtle_cur.y = turtle_cur.h = 0;
    forth_turtle_place();
}

static fix16 pop_fix(void) { return FIX16((int16_t)pop()); }

/* a fix16, rounded to a whole number */
static int16_t whole(fix16 v) { return (int16_t)((v + 32768) >> 16); }

static void moved(bool ok)
{
    if (!ok)
        f_abort(ERR_FENCE);
}

/* the offset (whole steps) from the turtle to (x, y) on the stack */
static void offset(int32_t *dx, int32_t *dy)
{
    int16_t y = (int16_t)pop(), x = (int16_t)pop();
    *dx = (int32_t)x - whole(turtle_x());
    *dy = (int32_t)y - whole(turtle_y());
}

/* the whole number of degrees, 0..45, nearest atan(m / big), for 0 <=
   m <= big (both under 2^14): the count of whole a below 45 whose a +
   0.5 has m cos > big sin, by halving */
static uint8_t atan_deg(int32_t m, int32_t big)
{
    uint8_t lo = 0, hi = 45;
    while (lo < hi) {
        uint8_t a = (uint8_t)((lo + hi) >> 1);
        fix16 t = FIX16(a) + 32768;
        if (m * fix16_cos(t) > big * fix16_sin(t))
            lo = (uint8_t)(a + 1);
        else
            hi = a;
    }
    return lo;
}

/* TOWARDS: the heading from the turtle to (dx, dy), 0..359 */
static int16_t towards(int32_t dx, int32_t dy)
{
    int32_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (!ax && !ay)
        return 0;
    while (ax >= 16384 || ay >= 16384) {
        ax >>= 1;
        ay >>= 1;
    }
    int16_t p = ay <= ax ? atan_deg(ay, ax) : (int16_t)(90 - atan_deg(ax, ay)); /* from the x axis */
    if (dx < 0)
        p = (int16_t)(180 - p);
    if (dy < 0)
        p = (int16_t)(360 - p);
    int16_t h = (int16_t)(90 - p); /* a heading counts clockwise from north */
    while (h < 0)
        h = (int16_t)(h + 360);
    while (h >= 360)
        h = (int16_t)(h - 360);
    return h;
}

/* the square root of n, rounded */
static uint16_t isqrt(uint32_t n)
{
    uint32_t r = 0, bit = (uint32_t)1 << 30;
    while (bit > n)
        bit >>= 2;
    while (bit) {
        if (n >= r + bit) {
            n -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return (uint16_t)(n > r ? r + 1 : r); /* n is now n - r^2 */
}

BANKED_ENTRY void sys_dispatch11(uint8_t id)
{
    fix16 a;
    start();
    switch (id) {
    case X_FORWARD:
        moved(turtle_forward(pop_fix()));
        break;
    case X_BACK:
        moved(turtle_forward(-pop_fix()));
        break;
    case X_RIGHT:
        turtle_right(pop_fix());
        break;
    case X_LEFT:
        turtle_right(-pop_fix());
        break;
    case X_HOME:
        moved(turtle_home());
        break;
    case X_SETXY:
        a = pop_fix();
        moved(turtle_setxy(pop_fix(), a));
        break;
    case X_SETX:
        a = pop_fix();
        moved(turtle_setxy(a, turtle_y()));
        break;
    case X_SETY:
        a = pop_fix();
        moved(turtle_setxy(turtle_x(), a));
        break;
    case X_SETHEADING:
        turtle_setheading(pop_fix());
        break;
    case X_XCOR:
        push((uint16_t)whole(turtle_x()));
        break;
    case X_YCOR:
        push((uint16_t)whole(turtle_y()));
        break;
    case X_POS:
        push((uint16_t)whole(turtle_x()));
        push((uint16_t)whole(turtle_y()));
        break;
    case X_HEADING: {
        int16_t h = whole(turtle_heading());
        push((uint16_t)(h >= 360 ? h - 360 : h)); /* 359.6 is 0 */
        break;
    }
    case X_PENUP:
    case X_PENDOWN:
        turtle_pen(id == X_PENDOWN);
        break;
    case X_PENDOWNQ:
        push(turtle_pendown() ? 0xFFFF : 0);
        break;
    case X_SETPENCOLOR: {
        uint16_t c = pop();
        if (c > 255)
            f_abort(ERR_RANGE);
        turtle_setcolor((uint8_t)c);
        break;
    }
    case X_PENCOLOR:
        push(turtle_color());
        break;
    case X_PENPAINT:
    case X_PENERASE:
    case X_PENREVERSE:
        turtle_setpenmode((uint8_t)(PM_PAINT + (id - X_PENPAINT)));
        break;
    case X_SHOWTURTLE:
    case X_HIDETURTLE:
        turtle_show(id == X_SHOWTURTLE);
        break;
    case X_SHOWNQ:
        push(turtle_shown() ? 0xFFFF : 0);
        break;
    case X_CLEARSCREEN:
        turtle_clearscreen();
        break;
    case X_WRAP:
    case X_WINDOW:
    case X_FENCE:
        turtle_setmode((uint8_t)(TURTLE_WRAP + (id - X_WRAP)));
        break;
    case X_FILL: { /* FLOOD: the region the turtle is in, in its pen colour (Logo's FILL) */
        int16_t x = turtle_px(turtle_cur.x), y = turtle_py(turtle_cur.y);
        if (turtle_on_screen())
            b6_gfx_flood(x, y, turtle_cur.color);
        break;
    }
    case X_SETSHAPE: {
        uint16_t s = pop();
        if (s > SPR_SHAPE_TRIANGLE)
            f_abort(ERR_RANGE);
        turtle_cur.shape = (uint8_t)s;
        forth_turtle_place();
        break;
    }
    case X_SHAPE:
        push(turtle_cur.shape);
        break;
    case X_PUTSH:
    case X_GETSH: { /* 16 rows of 16 bytes, between data space and the shape */
        uint16_t s = pop(), a = pop();
        uint8_t row[16];
        if (s < 1 || s > SPR_SHAPES)
            f_abort(ERR_RANGE);
        for (uint8_t r = 0; r < 16; r++, a = (uint16_t)(a + 16)) {
            if (id == X_PUTSH) {
                for (uint8_t k = 0; k < 16; k++)
                    row[k] = d_peek((uint16_t)(a + k));
                spr_shape_put_row((uint8_t)s, r, row);
            } else {
                spr_shape_get_row((uint8_t)s, r, row);
                for (uint8_t k = 0; k < 16; k++)
                    d_poke((uint16_t)(a + k), row[k]);
            }
        }
        break;
    }
    case X_TOWARDS:
    case X_DISTANCE: {
        int32_t dx, dy;
        offset(&dx, &dy);
        push(id == X_TOWARDS ? (uint16_t)towards(dx, dy) : isqrt((uint32_t)(dx * dx + dy * dy)));
        break;
    }
    }
}
