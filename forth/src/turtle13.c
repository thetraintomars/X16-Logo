/* turtle13.c — X16 Forth's turtle words that bank 11 (the engine's) had
   no room for, in bank 13 (HIRES_BANK, with x16-kit/gfx's 640x480,
   where there was room): sys11.c passes them on (through main.c's
   b13_turtle_word).

     LABEL ( addr u -- )      the text at the turtle, its bottom left
                              corner, in the pen colour (x16-kit/gfx's
                              gfx_text, bank 15)
     FILLED ( colour xt -- )  runs xt, then fills the shape the turtle's
                              moves made in colour (even-odd: gfx_poly)
                              and outlines it in the pen colour: Logo's
                              FILLED colour [instructions], with the same
                              pixels
     TELL ( n -- ), WHO ( -- n )  turtle n (1-32, sprite n) is the one the
                              turtle words move
     DISTANCE ( x y -- n )    from the turtle to (x, y), rounded
   and the moving words' stack and answers, SETSPEED SETVELOCITY SPEED
   VELOCITY SETTRAIL (tmotion.c says what they do; it moves the turtles). */
#pragma clang section text = ".bank13.text" rodata = ".bank13.rodata"

#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"
#include "gfx.h"
#include "turtle.h"

/* the turtle's pixel (as bank 11's turtle_px, turtle_py) */
static int16_t turtle_pixel_x(fix16 x) { return (int16_t)((x + 0x8000) >> 16) + (int16_t)(gfx_width() / 2); }
static int16_t turtle_pixel_y(fix16 y) { return (int16_t)(gfx_height() / 2) - (int16_t)((y + 0x8000) >> 16); }

/* the square root of n, rounded */
static uint16_t isqrt(uint32_t n)
{
    uint32_t r = 0, b = (uint32_t)1 << 30;
    while (b > n)
        b >>= 2;
    while (b) {
        if (n >= r + b) {
            n -= r + b;
            r = (r >> 1) + b;
        } else {
            r >>= 1;
        }
        b >>= 2;
    }
    return (uint16_t)(n > r ? r + 1 : r); /* n is now n - r^2 */
}

#define FIX(n) ((fix16)(n) * 65536L)
static int16_t whole(fix16 v) { return (int16_t)((v + 32768) >> 16); }

/* a speed in steps a second, within 7620 (127 a frame) */
__attribute__((noinline)) static fix16 pop_v(void)
{
    int16_t v = (int16_t)pop();
    if (v > 7620 || v < -7620)
        f_abort(ERR_RANGE);
    return FIX(v);
}

BANKED_ENTRY void turtle_word13(uint8_t id)
{
    if (forth_tm_cur & 1)
        b16_tm(TM_PULL); /* a moving turtle: where it is now */
    switch (id) {
    case X_LABEL: { /* ( addr u -- ) */
        uint16_t u = pop(), a = pop();
        char text[80]; /* (on the C stack, resident: bank 15 reads it) */
        uint8_t n = u < sizeof text ? (uint8_t)u : (uint8_t)sizeof text;
        for (uint8_t k = 0; k < n; k++)
            text[k] = (char)d_peek((uint16_t)(a + k));
        b15_gfx_text(turtle_pixel_x(turtle_cur.x), turtle_pixel_y(turtle_cur.y), text, n, turtle_ink());
        break;
    }
    case X_FILLED: { /* ( colour xt -- ) */
        uint16_t xt = pop(), c = pop();
        if (c > 255)
            f_abort(ERR_RANGE);
        forth_poly_n = 0;
        forth_poly_over = 0;
        turtle_wox = turtle_woy = 0;
        forth_poly_note(turtle_pixel_x(turtle_cur.x), turtle_pixel_y(turtle_cur.y));
        forth_poly_on = 1;
        uint8_t r = forth_execute(xt);
        forth_poly_on = 0;
        if (r)
            f_abort(r);
        if (forth_poly_over)
            f_abort(ERR_RANGE); /* more than GFX_POLY_POINTS moves */
        uint16_t n = forth_poly_n;
        /* newest point first, as X16 Logo keeps them (a list), so the
           same drawing gives the same pixels: an edge's crossings are
           worked out from its first end, and so is a slanted line */
        for (uint16_t a = 0, b = (uint16_t)(n - 1); a < b; ++a, --b) {
            int16_t t = gfx_poly_x[a];
            gfx_poly_x[a] = gfx_poly_x[b];
            gfx_poly_x[b] = t;
            t = gfx_poly_y[a];
            gfx_poly_y[a] = gfx_poly_y[b];
            gfx_poly_y[b] = t;
        }
        b15_gfx_poly(n, (uint8_t)c);
        uint8_t ink = turtle_ink();
        for (uint16_t k = 1; n > 1 && k <= n; ++k) {
            uint16_t e = k < n ? k : 0; /* then back to the start */
            b7_turtle_edge_line(gfx_poly_x[k - 1], gfx_poly_y[k - 1], gfx_poly_x[e], gfx_poly_y[e], ink,
                                LINE_CLIPPED);
        }
        break;
    }
    case X_TELL: { /* ( n -- ) */
        uint16_t n = pop();
        if (n < 1 || n > TURTLE_COUNT)
            f_abort(ERR_RANGE);
        if (n != turtle_num)
            b17_turtle_swap_in((uint8_t)n);
        b16_tm(TM_CURRENT); /* its motion bits, and where it is if it moves */
        break;
    }
    case X_WHO:
        push(turtle_num);
        break;
    case X_SETSPEED: { /* ( n -- ) */
        fix16 sp = pop_v();
        b11_turtle_aim_xy(sp);
        b16_tm_set(turtle_xy[0], turtle_xy[1], sp, true);
        break;
    }
    case X_SETVELOCITY: { /* ( vx vy -- ) */
        fix16 vy = pop_v(), vx = pop_v();
        b16_tm_set(vx, vy, 0, false);
        break;
    }
    case X_SPEED: {
        int32_t x = whole(b16_tm_get(0)), y = whole(b16_tm_get(1));
        push(!(forth_tm_cur & 1)   ? 0
             : forth_tm_cur & 2     ? (uint16_t)whole(b16_tm_get(2))
                                    : isqrt((uint32_t)(x * x + y * y)));
        break;
    }
    case X_VELOCITY: {
        bool m = forth_tm_cur & 1;
        push(m ? (uint16_t)whole(b16_tm_get(0)) : 0);
        push(m ? (uint16_t)whole(b16_tm_get(1)) : 0);
        break;
    }
    case X_SETTRAIL: { /* ( n -- ): 0 a line, 1-255 a dot every n frames */
        uint16_t n = pop();
        if (n > 255)
            f_abort(ERR_RANGE);
        forth_dotn[turtle_num - 1] = (uint8_t)n;
        forth_dotc[turtle_num - 1] = 0;
        break;
    }
    case X_DISTANCE: {
        int16_t y = (int16_t)pop(), x = (int16_t)pop();
        int32_t dx = (int32_t)x - (int16_t)((turtle_cur.x + 32768) >> 16);
        int32_t dy = (int32_t)y - (int16_t)((turtle_cur.y + 32768) >> 16);
        push(isqrt((uint32_t)(dx * dx + dy * dy)));
        break;
    }
    }
}
