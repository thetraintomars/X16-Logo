/*
 * fill.c — FILL and LABEL. Code bank BANK_GRAPHICS2 (13).
 *
 * FILL (UCBLogo): fills the region of the screen the turtle is in, in
 * the pen colour. The region is the turtle's pixel and every pixel of
 * the same colour joined to it across, up or down, so any line in
 * another colour bounds it. In 320x240 the fill is solid; in 640x480 a
 * pen colour that isn't one of the four fills with its dither pattern
 * (fill_at_impl). Bitmap and procedural fills are for later
 * (docs/NEXT.md).
 *
 * The fill is x16-kit/gfx's gfx_flood (2026-12-29: it was this file's),
 * a row at a time, its remembered pixels on the evaluator stack (two
 * fixnums each: src/gfx_config.h), so no other memory is needed and no
 * recursion.
 *
 * LABEL text (UCBLogo): the text, as PRINT shows it, drawn on the
 * graphics screen in the pen colour with the X16's own 8x8 ISO font
 * (x16-kit/gfx's gfx_text and font_iso.inc; docs/THIRD_PARTY.md), its
 * bottom left corner at the turtle. Always across the screen, whatever the turtle's heading; the
 * turtle doesn't move; characters off the screen are left out.
 *
 * .POLYEND colour (FILLED's end; lib/LOGOLIB/FILLED.LG runs the
 * instructions between .POLYSTART and this): fills the polygon through
 * the points the turtle visited, then outlines it in the pen colour, as
 * UCBLogo's FILLED. The fill is x16-kit/gfx's gfx_poly (2026-12-29: it
 * was this file's), by rows, even-odd: on each row, where
 * the edges cross it, sorted, and the spans between pairs of crossings.
 * An edge counts from its top row to just above its bottom one, so a
 * corner where two edges meet counts once; the outline covers the rows
 * that leaves.
 *
 * Both need only the turtle's pixel and pen colour (through far.c
 * turtle_pixel) and the HAL's gfx_read, gfx_scan and gfx_span (in bank
 * 13 on the X16; in hi-res they go on to bank 15 through resident
 * stubs). FILLAT (prims/draw.c) uses the same flood.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank13.text" rodata = ".bank13.rodata"
#endif

#include "core/bank.h"
#include "core/divide.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/memmap.h"
#include "core/stack.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "services/turtle.h"


/* FILL's flood is x16-kit/gfx's gfx_flood (its gfx_flood.c, in this
   bank: src/gfx_config.h, which keeps its pixels waiting on the
   evaluator stack and a dithered pen's runs here, as this file did) */
obj fill_runs = NIL;

/* Fill from pixel x, y (on the screen) in colour pen: FILL at the
   turtle, FILLAT (prims/draw.c, bank 14, through fill_at in far.c) at
   any pixel. */
BANKED_ENTRY void fill_at_impl(int16_t x, int16_t y, uint8_t pen) { gfx_flood(x, y, pen); }

obj p_fill(void)
{
    int16_t x, y;
    uint8_t pen;
    if (turtle_pixel(&x, &y, &pen))   /* else the turtle is off the screen */
        fill_at_impl(x, y, pen);
    return NOVALUE;
}

obj p_label(void)
{
    int16_t x, y;
    uint8_t pen;
    turtle_pixel(&x, &y, &pen);   /* even off the screen: the text may show */
    uint8_t n = print_text(pargs[0], txt_a);
    gfx_text(x, y, txt_a, n, pen);   /* x16-kit/gfx (gfx_text.c, in this bank) */
    return NOVALUE;
}

/* .POLYSTART: FILLED's start. Records from the turtle's pixel; then
   move_to (services/turtle.c) notes each move. Here, not in the full
   turtle bank, as it needs only the pixel. */
obj p_polystart(void)
{
    int16_t x, y;
    uint8_t pen;
    turtle_pixel(&x, &y, &pen);
    poly_pts = NIL;
    poly_n = 1;
    poly_over = false;
    poly_ox = poly_oy = 0;
    poly_pts = cons(mkfix(y), NIL);   /* the start; one cons at a time, */
    poly_pts = cons(mkfix(x), poly_pts);   /* each held by the root */
    poly_on = true;
    return NOVALUE;
}

/* the polygon's points on the evaluator stack (src/gfx_config.h
   GFX_POLY_X, GFX_POLY_Y), for x16-kit/gfx's gfx_poly */
uint16_t poly_base;

obj p_polyend(void)
{
    int32_t c = arg_int(0);
    if (c < 0 || c > 255)
        err_bad_input(pargs[0]);
    if (!poly_on)
        return NOVALUE;   /* no .POLYSTART: nothing recorded */
    poly_on = false;
    if (poly_over) {
        poly_pts = NIL;
        err_simple(7, BSTR("Too many turtle moves for FILLED"));
    }
    /* the points onto the evaluator stack, as an array (oldest last;
       the order round the polygon is all that matters) */
    uint16_t base = sp, n = poly_n;
    for (obj p = poly_pts; p != NIL; p = cdr(cdr(p))) {
        spush(car(p));
        spush(car(cdr(p)));
    }
    poly_pts = NIL;
    poly_base = base;
    gfx_poly(n, (uint8_t)c);   /* x16-kit/gfx: the fill, by rows (gfx_poly.c, in this bank) */
    if (n > 1)   /* no moves: no outline either (UCBLogo draws none) */
        turtle_outline(base, n);   /* (points only; the edge list is above them) */
    sp = base;
    return NOVALUE;
}
