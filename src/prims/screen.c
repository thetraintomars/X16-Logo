/* screen.c — the graphics modes (Step 8d): SETRES 320 / SETRES 640 (and
   LORES / HIRES), SETHIRESCOLORS, SETDITHER (not in UCBLogo); and the
   text window, as UCBLogo: CLEARTEXT/CT, CURSOR, SETCURSOR. Code bank
   BANK_TURTLES (14). The modes and the window are the HAL's (hal.h
   gfx_set_mode, con_cursor; hal/hires.c). */
#if defined(HAL_X16)
#pragma clang section text = ".bank14.text" rodata = ".bank14.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/evalint.h"
#include "prims/prims.h"
#include "services/turtle.h"

void show_graphics(void);   /* prims/draw.c */
uint8_t whole_in(obj x, uint8_t lo, uint8_t hi);   /* shapes.c, this bank */

/* Mode m: the screen cleared, every turtle home at heading 0 (the
   turtle field is the new screen's size: one step is one pixel, so
   +-320 x +-240 in 640x480), and the graphics shown. Pens, shapes and
   which turtles are shown stay. */
static obj set_res(uint8_t m)
{
    gfx_set_mode(m);
    turtle_resize();
    turtles_home_all();
    show_graphics();
    return NOVALUE;
}

/* SETRES width: 320 (320x240, 256 colours) or 640 (640x480, 4) */
obj p_setres(void)
{
    int32_t w = arg_int(0);   /* "320 and 320.0 too */
    if (w == 320)
        return set_res(GFX_LORES);
    if (w == 640)
        return set_res(GFX_HIRES);
    err_bad_input(pargs[0]);
}

obj p_hires(void) { return set_res(GFX_HIRES); }
/* RES: the width SETRES was given, 320 or 640 */
obj p_res(void) { return mkfix(gfx_mode_get() == GFX_HIRES ? 640 : 320); }
obj p_lores(void) { return set_res(GFX_LORES); }

/* SETSPLIT rows: SPLITSCREEN's rows of text under the drawing, 1-29 (5
   at the start); twice as many in 640x480. Not in UCBLogo. */
obj p_setsplit(void)
{
    int32_t n = arg_int(0);
    if (n < 1 || n > 29)
        err_bad_input(pargs[0]);
    screen_split_rows((uint8_t)n);
    return NOVALUE;
}

/* LASTERROR: the last error message printed, and its line, again
   (core/pause.c keeps them). Not in UCBLogo. */
obj p_lasterror(void) { return pause_op(ERR_SHOW); }

/* SETHIRESCOLORS [c1 c2 c3 c4]: the 640x480 mode's four colours, as
   pen colours 0-255 (they become palette entries 240-243) */
obj p_sethirescolors(void)
{
    obj l = pargs[0];
    uint8_t c[4];
    uint8_t n = 0;
    if (!is_list(l))
        err_bad_input(l);
    for (obj p = l; p != NIL; p = cdr(p)) {
        if (n == 4)
            err_bad_input(l);
        c[n++] = whole_in(car(p), 0, 255);
    }
    if (n != 4)
        err_bad_input(l);
    gfx_hires_colors(c);
    return NOVALUE;
}

/* SETDITHER "true / "false: other colours as patterns of the four, or
   as the nearest one */
obj p_setdither(void)
{
    gfx_dither(arg_truth(0));
    return NOVALUE;
}

/* ---- the text window ------------------------------------------------- */

/* CLEARTEXT, CT: the text window blank, the cursor at its top left */
obj p_cleartext(void)
{
    con_clear_text();
    return NOVALUE;
}

/* CURSOR: [column row] in the text window, from its top left */
obj p_cursor(void)
{
    uint8_t x, y;
    con_cursor(&x, &y);
    obj l = cons(mkfix(y), NIL);   /* fixnums: nothing for GC to lose */
    PROTECT(l);
    l = cons(mkfix(x), l);
    UNPROTECT(1);
    return l;
}

/* SETCURSOR [column row]: two whole numbers inside the window; anything
   else is an error naming the list, as UCBLogo */
obj p_setcursor(void)
{
    obj l = pargs[0];
    if (!is_list(l) || l == NIL || cdr(l) == NIL || cdr(cdr(l)) != NIL)
        err_bad_input(l);
    obj x = car(l), y = car(cdr(l));
    if (!IS_FIX(x) || !IS_FIX(y) || fixval(x) < 0 || fixval(y) < 0 ||
        !con_set_cursor((uint16_t)fixval(x), (uint16_t)fixval(y)))
        err_bad_input(l);
    return NOVALUE;
}
