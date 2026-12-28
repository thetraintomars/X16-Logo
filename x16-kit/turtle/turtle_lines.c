/* turtle_lines.c — the turtle's lines past the screen's edges: wrapped
   (WRAP) and clipped (WINDOW), and a trail as the edge mode would draw
   it (turtle.h). TURTLE_LINES_BANK on the X16 if defined
   (turtle_place.h); the same on a PC. Part of x16-kit (MIT licence; see
   README.md). From X16 Logo's services/lines.c. A line wholly on the
   screen is gfx's gfx_line, called by the engine directly; only lines
   that cross an edge come here. */
#include "turtle_place.h"
#if defined(__mos__) && defined(TURTLE_LINES_BANK)
TURTLE_PLACE_IN(TURTLE_LINES_BANK)
#endif

#include "gfx.h"
#include "turtle.h"

#if defined(TURTLE_SDIV32)
#define sdiv TURTLE_SDIV32
#else
/* a / b, signed, by shifts (llvm-mos's would go resident) */
static int32_t sdiv(int32_t a, int32_t b)
{
    bool neg = (a < 0) != (b < 0);
    uint32_t u = a < 0 ? (uint32_t)-a : (uint32_t)a, d = b < 0 ? (uint32_t)-b : (uint32_t)b;
    uint32_t q = 0, r = 0;
    for (uint8_t k = 0; k < 32; k++) {
        r = r << 1 | u >> 31;
        u <<= 1;
        q <<= 1;
        if (r >= d) {
            r -= d;
            q |= 1;
        }
    }
    return neg ? -(int32_t)q : (int32_t)q;
}
#endif

static int16_t scr_w, scr_h;   /* the screen's size in pixels */
static uint8_t draw_c;          /* the colour being drawn in */

/* at each entry: the screen's size now, and the colour */
static void size_up(uint8_t c)
{
    scr_w = (int16_t)gfx_width();
    scr_h = (int16_t)gfx_height();
    draw_c = c;
}

/* Line in pixels, wrapping around the screen edges: the same Bresenham
   walk as gfx_line, with each pixel wrapped. */
static __attribute__((noinline)) void wrapped_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    int16_t dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int16_t dy = y1 > y0 ? y0 - y1 : y1 - y0;   /* negative */
    int8_t sx = x0 < x1 ? 1 : -1;
    int8_t sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy;
    int16_t cx = x0, cy = y0;   /* wrapped position (x0, y0 on screen) */
    bool skip = gfx_xor == GFX_XOR_TAIL && (x0 != x1 || y0 != y1); /* gfx.h */
    for (;;) {
        if (!skip)
            gfx_plot(cx, cy, draw_c);
        skip = false;
        if (x0 == x1 && y0 == y1)
            break;
        int16_t e2 = err * 2;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
            cx += sx;
            if (cx == scr_w)
                cx = 0;
            else if (cx < 0)
                cx = scr_w - 1;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
            cy += sy;
            if (cy == scr_h)
                cy = 0;
            else if (cy < 0)
                cy = scr_h - 1;
        }
    }
}

/* outcode for Cohen-Sutherland clipping */
static uint8_t outcode(int16_t x, int16_t y)
{
    uint8_t c = 0;
    if (x < 0) c |= 1;
    else if (x >= scr_w) c |= 2;
    if (y < 0) c |= 4;
    else if (y >= scr_h) c |= 8;
    return c;
}

/* a + (b - a) * (t - ta) / (tb - ta), the coordinate where a clipped
   line crosses an edge */
static __attribute__((noinline)) int16_t lerp(int16_t a, int16_t b, int16_t t, int16_t ta, int16_t tb)
{
    return a + (int16_t)sdiv((int32_t)(b - a) * (t - ta), tb - ta);
}

/* Line in pixels, clipped to the screen (WINDOW mode). */
static __attribute__((noinline)) void clipped_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    uint8_t c0 = outcode(x0, y0), c1 = outcode(x1, y1);
    for (;;) {
        if (!(c0 | c1)) {
            gfx_line(x0, y0, x1, y1, draw_c);
            return;
        }
        if (c0 & c1)
            return;   /* entirely off one side */
        uint8_t c = c0 ? c0 : c1;
        int16_t x, y;
        if (c & 12) {
            y = c & 8 ? scr_h - 1 : 0;
            x = lerp(x0, x1, y, y0, y1);
        } else {
            x = c & 2 ? scr_w - 1 : 0;
            y = lerp(y0, y1, x, x0, x1);
        }
        if (c == c0) {
            x0 = x;
            y0 = y;
            c0 = outcode(x0, y0);
        } else {
            x1 = x;
            y1 = y;
            c1 = outcode(x1, y1);
        }
    }
}

/* a line from pixel (x0, y0), on the screen, to (x1, y1), which may be
   past an edge: wrapped or clipped (turtle.c move_to). noinline: a
   program may reach it through a FAR wrapper. */
__attribute__((noinline)) void turtle_edge_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                                                uint8_t c, uint8_t how)
{
    size_up(c);
    if (how == LINE_WRAPPED)
        wrapped_line(x0, y0, x1, y1);
    else
        clipped_line(x0, y0, x1, y1);
}

/* a moving turtle's trail, from pixel (x0, y0) on the screen to (x1,
   y1), which may be past an edge in WRAP or WINDOW: as its line would be */
__attribute__((noinline)) void turtle_trail_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                                                 uint8_t c)
{
    turtle_edge_line(x0, y0, x1, y1, c, turtle_mode_now == TURTLE_WRAP ? LINE_WRAPPED : LINE_CLIPPED);
}
