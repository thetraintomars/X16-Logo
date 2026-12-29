/* sys6.c — the Forth prototype's sixth system bank: the X16's own words
   below X8_FIRST (fsys.h's second set of numbers, through f_x16). Graphics so far, over x16-kit/gfx (the same
   code X16 Logo draws with; its banks: gfx_config.h), with Logo's names
   where they fit a stack: LORES HIRES SETRES RES CLEAN SETPIXEL PIXEL
   LINE SETPALETTE PALETTE SETHIRESCOLORS SETDITHER, and TEXTSCREEN
   (back to the 80x60 text screen) and SCREEN-CHECKSUM (for tests); and
   the mouse and joysticks over x16-kit/input (input_config.h): MOUSEPOS
   CLICKPOS BUTTON? BUTTON JOYSTICK JOYSTICK?; FILLAT ( x y colour -- ),
   x16-kit/gfx's flood fill.
   Compiled code reaches them through f_x16, the interpreter through
   main.c's sys6_far. Sound is sys7.c's, in bank 7. */
#pragma clang section text = ".bank6.text" rodata = ".bank6.rodata"

#include <cbm.h>
#include <cx16.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"
#include "console.h" /* x16-kit/console: the screens' text */
#include "gfx.h"
#include "gfx_io.h"
#include "input.h"
#include "turtle_sprite.h"

/* The screen. gfx's 320x240 is the KERNAL's screen mode $80, which gfx
   keeps as it finds it the first time: so the first graphics word sets
   mode $80 and 320x240 before anything else. 640x480 needs an 80x60 text
   layer, which mode $80's isn't (it manages 40x30, and the rest of the
   cells would cover the bitmap): so it is the KERNAL's mode 0 (80x60
   text, at 640x480's scale) with the text's background made colour 0,
   which VERA shows as transparent, and layer 0 (gfx's bitmap) turned on.
   TEXTSCREEN goes back to mode 0 as it starts, white on blue. The
   colours are set with the KERNAL's control codes (a colour, $01 to
   swap the two, white, $93 to clear), so text printed later has them. */
uint8_t gfx_on; /* resident: sys11.c reads it */
uint8_t xor_on; /* SETXOR's (gfx13.c): GFX_XOR or 0; resident (fx16.s reads it too) */
_Static_assert(X_SETPIXEL == 5 && X_PIXEL == 6, "forth.inc's X_SETPIXEL, X_PIXEL (fx16.s)");
#define in_gfx gfx_on

/* the console after a screen mode change (x16-kit/console, fcon.c): on
   the KERNAL's text map again, 80 x 60 or 40 x 30, the layout given */
static void console_for(bool wide, uint8_t layout)
{
    con_init();
    con_resize(wide);
    screen_set(layout);
}

/* the mouse's range: the screen's 8-pixel cells (x16-kit/input), so
   MOUSEPOS is in its pixels: 320x240, or 640x480 in HIRES and the text
   screen (mode 0, 80x60) */
static void mouse_range(void)
{
    if (in_gfx && gfx_m == GFX_LORES)
        mouse_on(40, 30);
    else
        mouse_on(80, 60);
}

static void graphics(uint8_t m)
{
    if (!in_gfx) {
        cx16_k_screen_mode_set(0x80);
        gfx_set_mode(GFX_LORES); /* gfx keeps mode $80's layer 0 */
        in_gfx = 1;
    }
    if (m == GFX_HIRES) {
        cx16_k_screen_mode_set(0x00);
        gfx_set_mode(GFX_HIRES);
        VERA.display.video |= 0x10; /* layer 0 on */
        console_for(true, SCREEN_SPLIT); /* 10 rows of 80 under the picture */
    } else {
        if (gfx_m == GFX_HIRES)
            cx16_k_screen_mode_set(0x80);
        gfx_set_mode(GFX_LORES);
        console_for(false, SCREEN_SPLIT); /* 5 rows of 40 */
    }
    if (ms_on)
        mouse_range(); /* the pointer's range follows */
    if (turtle_on)
        b11_turtle_resize(); /* the turtle home at the new size (sys11.c) */
    if (sprites_up)
        b16_sprite_resize(); /* the moving sprites' screen (sys16.c) */
}

/* a percent (0-100) as a palette level 0-15, and back (as Logo) */
static uint8_t level(uint16_t p)
{
    if (p > 100)
        f_abort(ERR_RANGE);
    return (uint8_t)((p * 15 + 50) / 100);
}

static uint16_t percent(uint8_t l) { return (uint16_t)((l * 100 + 7) / 15); }

static uint8_t colour(uint16_t c)
{
    if (c > 255)
        f_abort(ERR_RANGE);
    return (uint8_t)c;
}

/* the X16's words' names and numbers, and how many words and constants
   there are, for sys2.c's start-up (fsys.h: the program's table, in bank
   X16_TABLE_BANK) */
const char x16_names[] = X16WORDS(XW_NAME) X16CONSTS(XC_NAME); /* the constants' after */
const uint8_t x16_ids[] = {X16WORDS(XW_ID)};
const uint8_t x16_count[2] = {0 X16WORDS(XW_COUNT), 0 X16CONSTS(XC_COUNT)};

BANKED_ENTRY void sys_dispatch6(uint8_t id)
{
    if (id >= X_DIR) {
        b17_dos_word(id); /* the file system's words: bank 17 (dos17.c) */
        return;
    }
    if (id >= X_SETXOR) {
        b13_gfx_word(id); /* SETXOR FILLRECT LABELAT FILLPOLY: bank 13 (gfx13.c) */
        return;
    }
    uint16_t a, b, c, d;
    switch (id) {
    case X_LORES:
        graphics(GFX_LORES);
        break;
    case X_HIRES:
        graphics(GFX_HIRES);
        break;
    case X_SETRES: /* ( 320|640 -- ) */
        a = pop();
        if (a != 320 && a != 640)
            f_abort(ERR_RANGE);
        graphics(a == 640 ? GFX_HIRES : GFX_LORES);
        break;
    case X_RES:
        push(gfx_m ? 640 : 320);
        break;
    case X_CLEAN:
        gfx_clear(0);
        break;
    case X_SETPIXEL: /* ( x y colour -- ) */
        c = pop();
        b = pop();
        a = pop();
        gfx_xor = xor_on; /* SETXOR's (the turtle sets and clears its own) */
        gfx_plot((int16_t)a, (int16_t)b, colour(c));
        gfx_xor = 0;
        break;
    case X_FILLAT: /* ( x y colour -- ): the flood fill from that pixel */
        c = pop();
        b = pop();
        a = pop();
        if ((int16_t)a >= 0 && (int16_t)b >= 0 && a < gfx_width() && b < gfx_height())
            b15_gfx_flood((int16_t)a, (int16_t)b, colour(c));
        else
            colour(c); /* (its mistake, even off the screen) */
        break;
    case X_PIXEL: /* ( x y -- colour ) */
        b = pop();
        push(b15_gfx_read((int16_t)pop(), (int16_t)b)); /* the fill helpers: bank 15 */
        break;
    case X_LINE: /* ( x1 y1 x2 y2 colour -- ) */
        c = pop();
        d = pop();
        b = pop();
        a = pop();
        gfx_xor = xor_on;
        gfx_line((int16_t)pop(), (int16_t)a, (int16_t)b, (int16_t)d, colour(c));
        gfx_xor = 0;
        break;
    case X_SETPALETTE: { /* ( n r g b -- ), in percent */
        uint16_t rgb;
        uint8_t n;
        c = pop();
        b = pop();
        a = pop();
        n = colour(pop());
        rgb = (uint16_t)(level(a) << 8 | level(b) << 4 | level(c));
        if (hires_on && n >= 240 && n < 244)
            hires_saved[n - 240] = rgb; /* 640x480 has them: shown after */
        else
            pal_set(n, rgb);
        break;
    }
    case X_PALETTE: { /* ( n -- r g b ) */
        uint8_t n = colour(pop());
        uint16_t rgb = hires_on && n >= 240 && n < 244 ? hires_saved[n - 240] : pal_get(n);
        push(percent((uint8_t)(rgb >> 8 & 15)));
        push(percent((uint8_t)(rgb >> 4 & 15)));
        push(percent((uint8_t)(rgb & 15)));
        break;
    }
    case X_SETHIRESCOLORS: { /* ( c1 c2 c3 c4 -- ) */
        uint8_t four[4];
        int8_t k;
        for (k = 3; k >= 0; k--)
            four[k] = colour(pop());
        gfx_hires_colors(four);
        break;
    }
    case X_SETDITHER:
        gfx_dither(pop() != 0);
        break;
    case X_SPLITSCREEN: /* the picture with a strip of text under it */
    case X_FULLSCREEN:  /* the picture alone (the strip back at the prompt) */
        if (in_gfx)
            screen_set(id == X_SPLITSCREEN ? SCREEN_SPLIT : SCREEN_FULL);
        break;
    case X_TEXTSCREEN:
        if (in_gfx) {
            gfx_set_mode(GFX_LORES); /* the four colours given back */
            cx16_k_screen_mode_set(0x00);
            console_for(true, SCREEN_TEXT); /* 80 x 60, as at the start */
            in_gfx = 0;
            if (ms_on)
                mouse_range();
            if (turtle_on)
                spr_set(1, 0, 0, 0, false); /* the turtle hidden with the bitmap */
            if (sprites_up)
                b16_sprite_resize(); /* the text screen's 640x480 */
        }
        break;
    case X_MOUSEPOS:   /* ( -- x y ): the pointer, in the screen's pixels */
    case X_CLICKPOS:   /* ( -- x y ): where the last press was */
    case X_BUTTONQ:    /* ( -- flag ): a button held now */
    case X_BUTTON: {   /* ( -- n ): the last press's button (1 left, 2
                          right, 3 middle), 0 if none since the last BUTTON */
        struct mouse_state ms;
        if (!ms_on)
            mouse_range(); /* the first time: the pointer on, sampled */
        mouse_read(&ms, id == X_BUTTON);
        if (id == X_MOUSEPOS || id == X_CLICKPOS) {
            push((uint16_t)(id == X_MOUSEPOS ? ms.x : ms.cx));
            push((uint16_t)(id == X_MOUSEPOS ? ms.y : ms.cy));
        } else {
            push(id == X_BUTTON ? ms.click : ms.buttons ? 0xFFFF : 0);
        }
        break;
    }
    case X_JOYSTICK:    /* ( n -- buttons ): held now (input.h JOY_*), 0 if none */
    case X_JOYSTICKQ: { /* ( n -- flag ): connected */
        uint16_t held = 0, n = pop();
        bool c;
        if (n > 4)
            f_abort(ERR_RANGE);
        c = joy_read((uint8_t)n, &held);
        push(id == X_JOYSTICKQ ? (c ? 0xFFFF : 0) : c ? held : 0);
        break;
    }
    case X_SCREENSUM: { /* ( -- ud ) */
        uint32_t s = gfx_checksum();
        push((uint16_t)s);
        push((uint16_t)(s >> 16));
        break;
    }
    }
}
