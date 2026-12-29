/* gfx_flood.c — the flood fill, with GFX_FILL: gfx_flood (gfx.h), on the
   fill helpers; GFX_FILL_BANK if defined (gfx_place.h), with them. Part
   of x16-kit (MIT licence; see README.md). From X16 Logo's prims/fill.c
   (FILL, FILLAT).

   From a pixel, every pixel of its colour joined to it across, up or
   down is painted, so any line in another colour bounds the region. It
   works a row at a time: widen to the run of that colour on its row,
   paint the run (gfx_span), then look along the rows above and below and
   remember where each run of the colour starts. No recursion: the
   pixels waiting are kept by GFX_FLOOD_PUSH and the rest (the program's
   own store, or these arrays). In 640x480 a pen that isn't one of the
   four solid colours paints a dither pattern; when that pattern
   includes the colour being filled over, the flood would never end, so
   it floods in a solid colour, noting each run (GFX_FLOOD_SPAN), and
   paints the pattern over just those runs after. */
#include "gfx_place.h"
#if defined(GFX_FILL)
#if defined(__mos__) && defined(GFX_FILL_BANK)
GFX_PLACE(GFX_FILL_BANK)
#endif

#include "gfx.h"

/* The pixels waiting, and the runs noted: the program's store (Logo's
   evaluator stack and heap, src/gfx_config.h), or arrays of
   GFX_FLOOD_PIXELS pixels and GFX_FLOOD_RUNS runs; a fill that would
   need more leaves the rest unpainted. */
#if !defined(GFX_FLOOD_PUSH)
#if !defined(GFX_FLOOD_PIXELS)
#define GFX_FLOOD_PIXELS 256
#endif
#if !defined(GFX_FLOOD_RUNS)
#define GFX_FLOOD_RUNS 256
#endif
static int16_t fl_x[GFX_FLOOD_PIXELS], fl_y[GFX_FLOOD_PIXELS];
static uint16_t fl_n;
static int16_t fr_y[GFX_FLOOD_RUNS], fr_l[GFX_FLOOD_RUNS], fr_r[GFX_FLOOD_RUNS];
static uint16_t fr_n;
#define GFX_FLOOD_MARK uint16_t fl_base = fl_n
#define GFX_FLOOD_PUSH(x, y)                                                                       \
    do {                                                                                           \
        if (fl_n < GFX_FLOOD_PIXELS) {                                                             \
            fl_x[fl_n] = (x);                                                                      \
            fl_y[fl_n++] = (y);                                                                    \
        }                                                                                          \
    } while (0)
#define GFX_FLOOD_MORE (fl_n > fl_base)
#define GFX_FLOOD_POP(x, y)                                                                        \
    do {                                                                                           \
        --fl_n;                                                                                    \
        (x) = fl_x[fl_n];                                                                          \
        (y) = fl_y[fl_n];                                                                          \
    } while (0)
#define GFX_FLOOD_RUNS_BEGIN() (fr_n = 0)
#define GFX_FLOOD_SPAN(l, r, y)                                                                    \
    do {                                                                                           \
        if (fr_n < GFX_FLOOD_RUNS) {                                                               \
            fr_y[fr_n] = (y);                                                                      \
            fr_l[fr_n] = (l);                                                                      \
            fr_r[fr_n++] = (r);                                                                    \
        }                                                                                          \
    } while (0)
#define GFX_FLOOD_RUNS_PAINT(pen)                                                                  \
    do {                                                                                           \
        for (uint16_t i_ = 0; i_ < fr_n; i_++)                                                     \
            gfx_span(fr_l[i_], fr_r[i_], fr_y[i_], (pen));                                         \
    } while (0)
#define GFX_FLOOD_RUNS_END() ((void)0)
#endif

/* along row y from x0 to x1: remember the start of each run of colour
   old */
static void look(int16_t x0, int16_t x1, int16_t y, uint8_t old)
{
    if (y < 0 || y >= (int16_t)gfx_height())
        return;
    for (int16_t x = x0; x <= x1;) {
        x += gfx_scan(x, x1, y, old, true); /* to the next run's start */
        if (x > x1)
            break;
        GFX_FLOOD_PUSH(x, y);
        x += gfx_scan(x, x1, y, old, false); /* past the run */
    }
}

/* From pixel x, y, every joined pixel of colour old painted in pen,
   which must leave none of them reading as old (or it would never
   end); with runs, each run painted is noted too. */
static void flood(int16_t x, int16_t y, uint8_t old, uint8_t pen, bool runs)
{
    GFX_FLOOD_MARK;
    int16_t w = (int16_t)gfx_width();
    GFX_FLOOD_PUSH(x, y);
    while (GFX_FLOOD_MORE) {
        GFX_FLOOD_POP(x, y);
        if (gfx_read(x, y) != old)
            continue; /* painted since it was remembered */
        /* widen to the whole run of the old colour on this row */
        int16_t l = x + 1 - gfx_scan(x, 0, y, old, false);
        int16_t r = x - 1 + gfx_scan(x, w - 1, y, old, false);
        gfx_span(l, r, y, pen);
        if (runs)
            GFX_FLOOD_SPAN(l, r, y);
        look(l, r, y - 1, old);
        look(l, r, y + 1, old);
    }
}

/* noinline: a program may reach it through a FAR wrapper */
__attribute__((noinline)) void gfx_flood(int16_t x, int16_t y, uint8_t pen)
{
    uint8_t old = gfx_read(x, y);
    if (!gfx_leaves(pen, old)) {
        flood(x, y, old, pen, false);
        return;
    }
    if (gfx_solid(pen))
        return; /* already that colour: nothing to do */
    uint8_t temp = 240; /* 640x480: 240-243 are the four, solid */
    while (gfx_leaves(temp, old))
        ++temp;
    GFX_FLOOD_RUNS_BEGIN();
    flood(x, y, old, temp, true);
    GFX_FLOOD_RUNS_PAINT(pen);
    GFX_FLOOD_RUNS_END();
}
#endif
