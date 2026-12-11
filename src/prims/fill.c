/*
 * fill.c — FILL and LABEL. Code bank BANK_GRAPHICS2 (13).
 *
 * FILL (UCBLogo): fills the region of the screen the turtle is in, in
 * the pen colour. The region is the turtle's pixel and every pixel of
 * the same colour joined to it across, up or down, so any line in
 * another colour bounds it. A solid fill only, for now (patterns,
 * bitmaps and procedural fills are for later: docs/NEXT.md).
 *
 * The fill works a row at a time: from a pixel, widen to the run of
 * that colour on its row, paint the run (gfx_span), then look along the
 * rows above and below it and remember where each run of the colour
 * starts. The remembered pixels wait on the evaluator stack (two
 * fixnums each), so no other memory is needed and no recursion.
 *
 * LABEL text (UCBLogo): the text, as PRINT shows it, drawn on the
 * graphics screen in the pen colour with the X16's own 8x8 ISO font
 * (font_iso.inc; docs/THIRD_PARTY.md), its bottom left corner at the
 * turtle. Always across the screen, whatever the turtle's heading; the
 * turtle doesn't move; characters off the screen are left out.
 *
 * Both need only the turtle's pixel and pen colour (through far.c
 * turtle_pixel) and the
 * HAL's gfx_read, gfx_scan and gfx_span (all in bank 13 on the X16).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank13.text" rodata = ".bank13.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/memmap.h"
#include "core/stack.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "services/turtle.h"

#include "prims/font_iso.inc"

/* remember pixel x, y for later (on the evaluator stack) */
static void later(int16_t x, int16_t y)
{
    spush(mkfix(x));
    spush(mkfix(y));
}

/* along row y from x0 to x1: remember the start of each run of colour
   `old` */
static void look(int16_t x0, int16_t x1, int16_t y, uint8_t old)
{
    if (y < 0 || y >= (int16_t)gfx_height())
        return;
    for (int16_t x = x0; x <= x1;) {
        x += gfx_scan(x, x1, y, old, true);   /* to the next run's start */
        if (x > x1)
            break;
        later(x, y);
        x += gfx_scan(x, x1, y, old, false);   /* past the run */
    }
}

obj p_fill(void)
{
    int16_t x, y;
    uint8_t pen;
    if (!turtle_pixel(&x, &y, &pen))
        return NOVALUE;   /* the turtle is off the screen */
    uint8_t old = gfx_read(x, y);
    if (old == pen)
        return NOVALUE;   /* already that colour: nothing to do */
    uint16_t base = sp;
    int16_t w = (int16_t)gfx_width();
    later(x, y);
    while (sp > base) {
        y = (int16_t)fixval(spop());
        x = (int16_t)fixval(spop());
        if (gfx_read(x, y) != old)
            continue;   /* painted since it was remembered */
        /* widen to the whole run of the old colour on this row */
        int16_t l = x + 1 - gfx_scan(x, 0, y, old, false);
        int16_t r = x - 1 + gfx_scan(x, w - 1, y, old, false);
        gfx_span(l, r, y, pen);
        look(l, r, y - 1, old);
        look(l, r, y + 1, old);
    }
    return NOVALUE;
}

/* the 8 rows of character c's glyph, or 0 if the font has none */
static const uint8_t *glyph(uint8_t c)
{
    if (c >= 32 && c < 127)
        return font_ascii[c - 32];
    if (c >= 160)
        return font_latin[c - 160];
    return 0;
}

obj p_label(void)
{
    int16_t x, y;
    uint8_t pen;
    turtle_pixel(&x, &y, &pen);   /* even off the screen: the text may show */
    uint8_t n = print_text(pargs[0], txt_a);
    for (uint8_t i = 0; i < n; ++i, x += 8) {
        const uint8_t *g = glyph((uint8_t)txt_a[i]);
        if (!g)
            continue;
        for (uint8_t row = 0; row < 8; ++row) {
            uint8_t bits = g[row];
            int16_t py = (int16_t)(y - 7 + row);   /* bottom row at the turtle */
            for (int8_t b = 7; b >= 0; --b) {
                if (!(bits & (1u << b)))
                    continue;
                int16_t s = (int16_t)(x + 7 - b), e = s;   /* a run of set bits */
                while (b > 0 && (bits & (1u << (b - 1)))) {
                    --b;
                    ++e;
                }
                gfx_span(s, e, py, pen);
            }
        }
    }
    return NOVALUE;
}
