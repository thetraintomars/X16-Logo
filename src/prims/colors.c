/*
 * colors.c — SETBACKGROUND BACKGROUND SETPALETTE PALETTE (UCBLogo).
 * Code bank 14 (BANK_TURTLES: room; bank 7 is full in the release
 * build, which adds the line editor there).
 *
 * The background is palette entry 0: SETBACKGROUND copies the chosen
 * colour (a colour number, or [r g b] in percent) into entry 0, so the
 * screen's background changes at once and drawings stay. Colour 0 is
 * therefore "the background" (as in Apple and Atari Logo): PENERASE
 * draws in it, CLEARSCREEN clears to it. Colour 0's own colour (black,
 * or what SETPALETTE 0 made it) is kept in col0 for SETBACKGROUND 0.
 * Colours are VERA's 12-bit 0xRGB; UCBLogo's lists are percents.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank14.text" rodata = ".bank14.rodata"
#endif

#include "core/divide.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "hal/hal.h"
#include "hal/hires.h"
#include "hal/hires_io.h"
#include "prims/prims.h"

extern uint8_t hires_chosen[4];   /* hal/hires.c: the 640x480 mode's four */

static uint16_t col0;             /* colour 0's own colour (SETPALETTE 0) */
static uint8_t bg_num;            /* the background as set: a number ... */
static uint16_t bg_rgb;           /* ... or an RGB list (bg_list) */
static bool bg_list;

/* is entry c one the 640x480 mode has on loan (its own in hires_saved)? */
static bool on_loan(uint8_t c) { return hires_on && c >= 240 && c < 244; }

static uint16_t colour_rgb(uint8_t c)
{
    return !c ? col0 : on_loan(c) ? hires_saved[c - 240] : pal_get(c);
}

/* [r g b], each 0-100 percent, as 0xRGB (nearest sixteenth) */
static uint16_t rgb_arg(obj l)
{
    uint16_t rgb = 0;
    obj x = l;
    for (uint8_t i = 0; i < 3; ++i) {
        num n;
        int32_t v;
        if (!is_list(x) || x == NIL || !num_of(car(x), &n) || !num_to_int(&n, &v) || v < 0 ||
            v > 100)
            err_bad_input(l);
        rgb = (uint16_t)(rgb << 4 | udiv16((uint16_t)(v * 15 + 50), 100));
        x = cdr(x);
    }
    if (x != NIL)
        err_bad_input(l);
    return rgb;
}

static obj rgb_obj(uint16_t rgb)
{
    obj l = NIL;
    for (uint8_t i = 0; i < 3; ++i, rgb >>= 4)
        l = cons(mkfix((int16_t)udiv16((uint16_t)((rgb & 15) * 100 + 7), 15)), l);
    return l;
}

uint8_t whole_in(obj x, uint8_t lo, uint8_t hi);   /* shapes.c, this bank */
static uint8_t colour_arg(uint8_t i) { return whole_in(pargs[i], 0, 255); }

/* entry 0 shows the background; the 640x480 mode's copies follow */
static void show_bg(void)
{
    pal_set(0, bg_list ? bg_rgb : colour_rgb(bg_num));
    if (gfx_mode_get() == GFX_HIRES)
        gfx_hires_colors(hires_chosen);
}

obj p_setbackground(void)
{
    obj x = pargs[0];
    if (is_list(x)) {
        bg_rgb = rgb_arg(x);
        bg_list = true;
    } else {
        bg_num = colour_arg(0);
        bg_list = false;
    }
    show_bg();
    return NOVALUE;
}

obj p_background(void) { return bg_list ? rgb_obj(bg_rgb) : mkfix(bg_num); }

obj p_setpalette(void)
{
    uint8_t c = colour_arg(0);
    uint16_t rgb = rgb_arg(pargs[1]);
    if (!c)
        col0 = rgb;
    else if (on_loan(c))
        hires_saved[c - 240] = rgb;   /* shown when 320x240 gives it back */
    else
        pal_set(c, rgb);
    show_bg();   /* the background may be this colour; and in 640x480
                    the four, which may be mixed from it */
    return NOVALUE;
}

obj p_palette(void) { return rgb_obj(colour_rgb(colour_arg(0))); }
