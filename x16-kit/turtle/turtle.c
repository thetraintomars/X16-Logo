/* turtle.c — the turtle engine (turtle.h): TURTLE_BANK on the X16 if
   defined (turtle_place.h); the same on a PC. Part of x16-kit (MIT
   licence; see README.md). From X16 Logo's services/turtle.c, its ties
   to Logo (moving turtles, SETSCRUNCH, FILLED, the sprite) made the
   program's hooks. Draws through x16-kit/gfx (gfx_line, gfx_clear). */
#include "turtle_place.h"
#if defined(__mos__) && defined(TURTLE_BANK)
TURTLE_PLACE_IN(TURTLE_BANK)
#endif

#include "gfx.h"
#include "turtle.h"
#include "turtle_sprite.h"

#define ONE 65536L
#define HALF 32768L

/* the turtle (resident, as every variable of a banked file is: a
   program with several turtles swaps others in), the edge mode */
struct turtle_state turtle_cur = {0, 0, 0, true, true, 1, 0, PM_PAINT};
uint8_t turtle_mode_now = TURTLE_WRAP;
#define mode turtle_mode_now
#if defined(TURTLE_XY_OWN)
fix16 turtle_xy[2];
#endif
#if defined(TURTLE_WO_OWN)
int16_t turtle_wox, turtle_woy;
#endif
/* short names for the turtle's fields */
#define tx turtle_cur.x
#define ty turtle_cur.y
#define th turtle_cur.h
#define pen turtle_cur.pen
#define shown turtle_cur.shown
#define color turtle_cur.color
#define pmode turtle_cur.pmode

/* ---- the program's arithmetic, or the kit's ---- */
#if defined(TURTLE_SMOD32)
#define smod TURTLE_SMOD32
#else
/* a % b for b > 0, by shifts (llvm-mos's would go resident) */
static int32_t smod(int32_t a, int32_t b)
{
    uint32_t u = a < 0 ? (uint32_t)-a : (uint32_t)a, r = 0;
    for (uint8_t k = 0; k < 32; k++) {
        r = r << 1 | u >> 31;
        u <<= 1;
        if (r >= (uint32_t)b)
            r -= (uint32_t)b;
    }
    return a < 0 ? -(int32_t)r : (int32_t)r;
}
#endif
#if defined(TURTLE_UDIV32)
#define udiv32 TURTLE_UDIV32
#endif
#if defined(TURTLE_UDIV16)
#define udiv TURTLE_UDIV16
#else
static uint16_t udiv(uint16_t n, uint16_t d)
{
    uint16_t q = 0, r = 0;
    for (uint8_t k = 0; k < 16; k++) {
        r = (uint16_t)(r << 1 | n >> 15);
        n = (uint16_t)(n << 1);
        q = (uint16_t)(q << 1);
        if (r >= d) {
            r = (uint16_t)(r - d);
            q |= 1;
        }
    }
    return q;
}
#endif

/* ---- fixed-point trigonometry ----------------------------------------- */

/* sin(d) * 65536 for whole degrees d = 0..89, in 16 bits; sin 90 =
   65536 doesn't fit, so sin_at gives it */
static const uint16_t sin_tab[90] = {
    0,     1144,  2287,  3430,  4572,  5712,  6850,  7987,  9121,  10252, 11380, 12505,
    13626, 14742, 15855, 16962, 18064, 19161, 20252, 21336, 22415, 23486, 24550, 25607,
    26656, 27697, 28729, 29753, 30767, 31772, 32768, 33754, 34729, 35693, 36647, 37590,
    38521, 39441, 40348, 41243, 42126, 42995, 43852, 44695, 45525, 46341, 47143, 47930,
    48703, 49461, 50203, 50931, 51643, 52339, 53020, 53684, 54332, 54963, 55578, 56175,
    56756, 57319, 57865, 58393, 58903, 59396, 59870, 60326, 60764, 61183, 61584, 61966,
    62328, 62672, 62997, 63303, 63589, 63856, 64104, 64332, 64540, 64729, 64898, 65048,
    65177, 65287, 65376, 65446, 65496, 65526,
};

static fix16 sin_at(uint8_t d) { return d == 90 ? 65536L : (fix16)sin_tab[d]; }

/* angle reduced to [0, 360) degrees */
static fix16 norm360(fix16 d)
{
    const fix16 full = FIX16(360);
    if (d >= full || d < 0) {
        d = smod(d, full);
        if (d < 0)
            d += full;
    }
    return d;
}

/* sin of r in [0, 90] degrees. Between whole degrees a, with f the
   fraction in radians: sin(a + f) ~ sin a + f cos a - f^2/2 sin a
   (error < 1e-6; cos a = sin(90 - a) from the same table). */
static fix16 sin_q1(fix16 r)
{
    uint8_t i = (uint8_t)(r >> 16);
    fix16 s = sin_at(i);
    uint16_t f = (uint16_t)r;
    if (!f)
        return s;
    fix16 c = sin_at((uint8_t)(90 - i));
    fix16 fr = ((fix16)f * 1144 + 32768) >> 16; /* f degrees -> radians (pi/180 = 1144/65536) */
    return s + fix16_mul(fr, c) - fix16_mul((fr * fr) >> 17, s);
}

fix16 fix16_sin(fix16 deg)
{
    deg = norm360(deg);
    const fix16 q = FIX16(90);
    if (deg <= q)
        return sin_q1(deg);
    if (deg <= 2 * q)
        return sin_q1(2 * q - deg);
    if (deg <= 3 * q)
        return -sin_q1(deg - 2 * q);
    return -sin_q1(4 * q - deg);
}

fix16 fix16_cos(fix16 deg) { return fix16_sin(norm360(deg) + FIX16(90)); }

/* out of line: several callers, and inlining it grew X16 Logo's bank 4
   past its 8 KB */
__attribute__((noinline)) fix16 fix16_mul(fix16 a, fix16 b)
{
    bool neg = (a < 0) != (b < 0);
    uint32_t ua = a < 0 ? (uint32_t)-a : (uint32_t)a;
    uint32_t ub = b < 0 ? (uint32_t)-b : (uint32_t)b; /* <= 65536 */
    uint32_t r = (ua >> 16) * ub + (((ua & 0xFFFF) * ub) >> 16);
    return neg ? -(fix16)r : (fix16)r;
}

/* ---- screen coordinates ------------------------------------------------ */

/* Positions stay within +-TURTLE_LIMIT, so pixel coordinates (even off
   screen, in WINDOW mode) and line-drawing terms fit in 16 bits. */

static int16_t scr_w, scr_h; /* the screen's size */

__attribute__((noinline)) int16_t turtle_px(fix16 x) { return (int16_t)((x + HALF) >> 16) + scr_w / 2; }
__attribute__((noinline)) int16_t turtle_py(fix16 y) { return scr_h / 2 - (int16_t)((y + HALF) >> 16); }
#define px turtle_px
#define py turtle_py

static bool on_screen(int16_t x, int16_t y) { return x >= 0 && y >= 0 && x < scr_w && y < scr_h; }

/* s along the heading, as x and y parts (fix16), into TURTLE_XY.
   noinline: a program may reach it through a FAR wrapper. */
__attribute__((noinline)) void turtle_aim_xy(fix16 s)
{
    TURTLE_XY[0] = fix16_mul(s, fix16_sin(th));
    TURTLE_XY[1] = fix16_mul(s, fix16_cos(th));
    if (TURTLE_SCALED) /* in screen units */
        TURTLE_SCALE_IN();
}

/* v moved by whole multiples of size * ONE so that its pixel p lands in
   [0, size); dir is +1 for x and -1 for y (rows count downwards) */
static fix16 wrap_coord(fix16 v, int16_t p, int16_t size, int8_t dir)
{
    if (p >= 0 && p < size)
        return v;
    int16_t k = p >= 0 ? (int16_t)udiv((uint16_t)p, (uint16_t)size)
                       : -(int16_t)udiv((uint16_t)(size - 1 - p), (uint16_t)size);
    return v - (fix16)(k * dir) * size * ONE;
}

/* Move to (nx, ny), drawing if the pen is down. |nx|, |ny| <= 2 * LIMIT. */
static __attribute__((noinline)) bool move_to(fix16 nx, fix16 ny)
{
    const fix16 lim = FIX16(TURTLE_LIMIT);
    if (nx > lim || nx < -lim || ny > lim || ny < -lim)
        return false; /* keep positions within the limit */
    int16_t x0 = px(tx), y0 = py(ty), x1 = px(nx), y1 = py(ny);
    bool on = on_screen(x1, y1);
    TURTLE_ON_DRAW();
    if (mode == TURTLE_FENCE && !on)
        return false;

    if (pen) {
        /* a line on the screen is gfx's; one past an edge is drawn
           wrapped or clipped (turtle_lines.c) */
        uint8_t c = turtle_ink();
        gfx_xor = pmode == PM_REVERSE ? GFX_XOR_TAIL : 0; /* a shape's corners: each line starts where the last ended */
        if (mode == TURTLE_WRAP && !on)
            TURTLE_LINE(x0, y0, x1, y1, c, LINE_WRAPPED);
        else if (mode == TURTLE_WINDOW)
            TURTLE_LINE(x0, y0, x1, y1, c, LINE_CLIPPED);
        else
            gfx_line(x0, y0, x1, y1, c);
        gfx_xor = 0;
    }

    TURTLE_ON_POINT(x1 + TURTLE_WOX, y1 + TURTLE_WOY);
    if (mode == TURTLE_WRAP) {
        nx = wrap_coord(nx, x1, scr_w, 1);
        ny = wrap_coord(ny, y1, scr_h, -1);
        TURTLE_WOX += x1 - px(nx); /* how far WRAP has moved it */
        TURTLE_WOY += y1 - py(ny);
    }
    tx = nx;
    ty = ny;
    TURTLE_PUSH();
    TURTLE_PLACE();
    return true;
}

/* ---- public interface ------------------------------------------------- */

void turtle_init(void)
{
    scr_w = (int16_t)gfx_width();
    scr_h = (int16_t)gfx_height();
    pen = true;
    shown = true;
    color = 1;
    mode = TURTLE_WRAP;
    TURTLE_ON_INIT();
    turtle_clean();
    tx = ty = th = 0;
    TURTLE_PLACE();
}

void turtle_clean(void) { gfx_clear(0); }

void turtle_clearscreen(void)
{
    TURTLE_ON_DRAW();
    if (TURTLE_CS_CLEANS)
        turtle_clean();
    tx = ty = th = 0;
    TURTLE_PUSH();
    TURTLE_TURNED();
    TURTLE_PLACE();
}

bool turtle_home(void)
{
    th = 0;
    TURTLE_TURNED();
    return move_to(0, 0);
}

bool turtle_forward(fix16 dist)
{
    TURTLE_PULL();
    turtle_aim_xy(dist);
    return move_to(tx + TURTLE_XY[0], ty + TURTLE_XY[1]);
}

/* Positions are kept in screen units: the scale's factors times turtle
   steps (Logo's SETSCRUNCH, as UCBLogo's). Turtle steps go in here and
   come out of turtle_x and turtle_y. */
bool turtle_setxy(fix16 x, fix16 y)
{
    if (TURTLE_SCALED) {
        TURTLE_XY[0] = x;
        TURTLE_XY[1] = y;
        TURTLE_SCALE_IN();
        x = TURTLE_XY[0];
        y = TURTLE_XY[1];
    }
    return move_to(x, y);
}

/* the turtle's position in turtle steps, into TURTLE_XY */
static __attribute__((noinline)) void user_pos(void)
{
    TURTLE_PULL();
    TURTLE_XY[0] = tx;
    TURTLE_XY[1] = ty;
    if (TURTLE_SCALED)
        TURTLE_SCALE_OUT();
}

void turtle_right(fix16 deg)
{
    th = norm360(th + norm360(deg));
    TURTLE_TURNED();
    TURTLE_PLACE();
}

void turtle_setheading(fix16 deg)
{
    th = norm360(deg);
    TURTLE_TURNED();
    TURTLE_PLACE();
}

fix16 turtle_x(void)
{
    user_pos();
    return TURTLE_XY[0];
}
fix16 turtle_y(void)
{
    user_pos();
    return TURTLE_XY[1];
}
fix16 turtle_heading(void) { return th; }

void turtle_pen(bool down)
{
    pen = down;
    TURTLE_NOTE();
}
bool turtle_pendown(void) { return pen; }
void turtle_setcolor(uint8_t c)
{
    color = c;
    TURTLE_NOTE();
}
uint8_t turtle_color(void) { return color; }
void turtle_setpenmode(uint8_t m)
{
    pmode = m;
    turtle_pen(true);
}

void turtle_show(bool s)
{
    shown = s;
    TURTLE_NOTE();
    if (s)
        TURTLE_PLACE();
    else
        TURTLE_HIDE();
}

bool turtle_shown(void) { return shown; }
bool turtle_on_screen(void)
{
    TURTLE_PULL();
    return on_screen(px(tx), py(ty));
}

void turtle_setmode(uint8_t m)
{
    mode = m;
    TURTLE_ON_EDGE();
}

/* noinline: a program may reach it through a FAR wrapper */
__attribute__((noinline)) void turtle_screen_size(void)
{
    scr_w = (int16_t)gfx_width();
    scr_h = (int16_t)gfx_height();
    TURTLE_ON_EDGE();
}
uint8_t turtle_mode(void) { return mode; }

/* the sprite image for the turtle (turtle_sprite.h): its shape's, the
   triangle's every 20 degrees, or the turtle's every 10 */
uint8_t spr_turtle_image(void)
{
    /* the heading is in [0, 360), so k is 0..36, and 36 is 0 again (a
       compare, not a remainder) */
#if defined(udiv32)
    uint8_t k = (uint8_t)udiv32((uint32_t)(th + FIX16(5)), FIX16(10));
#else
    uint16_t d = (uint16_t)((th + FIX16(5)) >> 16); /* whole degrees: the same floor */
    uint8_t k = 0;
    while (d >= 10) {
        d = (uint16_t)(d - 10);
        ++k;
    }
#endif
    if (k == SPR_HEADINGS)
        k = 0;
    uint8_t s = turtle_cur.shape;
    if (s == SPR_SHAPE_TRIANGLE) {
        k = (uint8_t)((k + 1) >> 1); /* nearest 20 degrees */
        if (k == SPR_TRI_HEADINGS)
            k = 0;
        k += SPR_IMG_TRIANGLE;
    } else if (s) {
        k = (uint8_t)(SPR_IMG_SHAPE - 1 + s);
    }
    return k;
}
