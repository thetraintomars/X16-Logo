/* edit_screen.c — the editor's screen on the X16 (edit.h ed_screen,
   ed_row, ed_cursor), in EDIT_BANK with the editor. Part of x16-kit
   (MIT licence; see README.md). From X16 Logo's hal/x16/edscreen.c.

   The editor shows 80 x 60 text at full resolution (VERA scale 128) on
   layer 1, with a 128 x 64 map of its own at EDIT_MAP (16 KB), and the
   graphics layer and the sprites hidden. Leaving puts every register
   back, so the program's text and pictures reappear as they were. A
   program with something else at EDIT_MAP saves it in EDIT_ON_SCREEN
   (X16 Forth: its sprite images). */
#include "edit.h"

#if defined(EDIT_BANK)
EDIT_PLACE(EDIT_BANK)
#endif
/* an editor waits for keys: built for size, whatever the program's -O */
#pragma clang attribute push(__attribute__((minsize)), apply_to = function)

#include <cx16.h>

#define ED_STRIDE 256u  /* bytes a map row (128 cells) */
#define ATTR_TEXT 0x61  /* white on blue */
#define ATTR_REV  0x16  /* blue on white: the status line, the cursor */

static uint8_t saved_video, saved_hscale, saved_vscale;
static uint8_t saved_config, saved_mapbase;
static uint16_t saved_hscroll, saved_vscroll;

uint8_t ed_up;

/* data port 0 at a cell (x, y), stepping by 1, or not */
static void at(uint8_t x, uint8_t y, bool step)
{
    uint32_t a = EDIT_MAP + (uint32_t)y * ED_STRIDE + 2u * x;
    VERA.control = 0;
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)((a >> 16) & 1) | (step ? VERA_INC_1 : 0);
}

void ed_screen(bool on)
{
    if (on == ed_up) /* up already (back from F7 ...), or down already */
        return;
    ed_up = on;
    if (on)
        EDIT_ON_SCREEN(true);
    VERA.control = 0; /* DCSEL 0: video, scales */
    if (on) {
        saved_video = VERA.display.video;
        saved_hscale = VERA.display.hscale;
        saved_vscale = VERA.display.vscale;
        saved_config = VERA.layer1.config;
        saved_mapbase = VERA.layer1.mapbase;
        saved_hscroll = VERA.layer1.hscroll;
        saved_vscroll = VERA.layer1.vscroll;
        for (uint8_t y = 0; y < ED_ROWS; ++y)
            ed_row(y, 0, 0, false); /* n = 0: s is not read */
        VERA.control = 0;
        /* map 128 x 64 (bits 4-5: width 128, 6-7: height 64), text mode
           as before (low bits) */
        VERA.layer1.config = (uint8_t)((1 << 6) | (2 << 4) | (saved_config & 0x0F));
        VERA.layer1.mapbase = (uint8_t)(EDIT_MAP >> 9);
        VERA.layer1.hscroll = 0;
        VERA.layer1.vscroll = 0;
        VERA.display.hscale = 128;
        VERA.display.vscale = 128;
        /* layer 1 only, no sprites; the output mode kept (bits 0-3) */
        VERA.display.video = (uint8_t)((saved_video & 0x0F) | 0x20);
    } else {
        VERA.layer1.config = saved_config;
        VERA.layer1.mapbase = saved_mapbase;
        VERA.layer1.hscroll = saved_hscroll;
        VERA.layer1.vscroll = saved_vscroll;
        VERA.display.hscale = saved_hscale;
        VERA.display.vscale = saved_vscale;
        VERA.display.video = saved_video;
        EDIT_ON_SCREEN(false);
    }
}

void ed_row(uint8_t y, const char *s, uint8_t n, bool reverse)
{
    uint8_t attr = reverse ? ATTR_REV : ATTR_TEXT;
    at(0, y, true);
    for (uint8_t x = 0; x < ED_COLS; ++x) {
        VERA.data0 = x < n ? (uint8_t)s[x] : ' ';
        VERA.data0 = attr;
    }
}

void ed_cursor(uint8_t x, uint8_t y, bool on)
{
    uint32_t a = EDIT_MAP + (uint32_t)y * ED_STRIDE + 2u * x + 1;
    VERA.control = 0;
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)((a >> 16) & 1);
    VERA.data0 = on ? ATTR_REV : ATTR_TEXT;
}

#pragma clang attribute pop
