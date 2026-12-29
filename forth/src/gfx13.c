/* gfx13.c — X16 Forth's graphics words that bank 6 had no room for, in
   bank 13 (HIRES_BANK): f_x16's numbers from X_SETXOR (fsys.h), which
   sys_dispatch6 passes here (main.c's b13_gfx_word). Tim, 2026-12-29:
   x16-kit/gfx's fast parts as words, each one call to the kit's routine.

     SETXOR ( flag -- )        while true, SETPIXEL and LINE XOR their
                               colour into the pixels (the same line again
                               takes it away); the turtle's PENREVERSE is
                               its own
     FILLRECT ( x1 y1 x2 y2 colour -- )  a filled rectangle, corners
                               inclusive, a run of pixels a row (gfx_rect)
     LABELAT ( addr u x y colour -- )  text in the X16's font, its first
                               character's bottom left pixel at x y
                               (gfx_text: LABEL's, without the turtle)
     FILLPOLY ( addr n colour -- )  the polygon through n points, x y cell
                               pairs in memory (2 cells each, at most 128),
                               filled even-odd (gfx_poly: FILLED's fill,
                               without the turtle; no outline)
   The rectangle, the text and the polygon are never XORed. */
#pragma clang section text = ".bank13.text" rodata = ".bank13.rodata"

#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"
#include "gfx.h"

extern uint8_t xor_on; /* sys6.c (resident) */

static uint8_t colour(uint16_t c)
{
    if (c > 255)
        f_abort(ERR_RANGE);
    return (uint8_t)c;
}

BANKED_ENTRY void gfx_word13(uint8_t id)
{
    switch (id) {
    case X_SETXOR:
        xor_on = pop() ? GFX_XOR : 0;
        break;
    case X_FILLRECT: {
        uint8_t c = colour(pop());
        int16_t y2 = (int16_t)pop(), x2 = (int16_t)pop(), y1 = (int16_t)pop(), x1 = (int16_t)pop();
        b15_gfx_rect(x1, y1, x2, y2, c);
        break;
    }
    case X_LABELAT: {
        char text[80]; /* (on the C stack, resident: bank 15 reads it) */
        uint8_t c = colour(pop());
        int16_t y = (int16_t)pop(), x = (int16_t)pop();
        uint16_t u = pop(), s = pop();
        uint8_t n = u < sizeof text ? (uint8_t)u : (uint8_t)sizeof text;
        for (uint8_t k = 0; k < n; k++)
            text[k] = (char)d_peek((uint16_t)(s + k));
        b15_gfx_text(x, y, text, n, c);
        break;
    }
    case X_FILLPOLY: {
        uint8_t c = colour(pop());
        uint16_t n = pop(), p = pop();
        if (n > GFX_POLY_POINTS)
            f_abort(ERR_RANGE);
        for (uint16_t k = 0; k < n; k++, p = (uint16_t)(p + 4)) {
            gfx_poly_x[k] = (int16_t)d_peek16(p);
            gfx_poly_y[k] = (int16_t)d_peek16((uint16_t)(p + 2));
        }
        b15_gfx_poly(n, c);
        break;
    }
    }
}
