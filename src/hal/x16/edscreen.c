/* edscreen.c — the editor's screen on the X16 (hal.h ed_*). Code bank
 * 21 (moved from 11 for F6 Find, 2026-12-20), with the editor
 * (services/editor.c).
 *
 * The console is 40x30 text over the 320x240 graphics, both doubled in
 * size (VERA scale 64). The editor shows 80x60 text at full resolution
 * (scale 128) on layer 1 with a map of its own at ED_MAP in free video
 * memory (after the turtle images, see vera.h), with the graphics layer
 * and the sprites hidden. Leaving puts every register back, so the
 * console's text and the turtle's picture reappear as they were.
 */
#if !defined(LOGO_SELFTEST)
#pragma clang section text = ".bank21.text" rodata = ".bank21.rodata"
#endif

#include <cx16.h>

#include "hal/hal.h"
#include "vera.h"

#define ED_MAP     0x14400UL   /* 128 x 64 cells x 2 bytes = 16 KB */
#define ED_STRIDE  256u        /* bytes per map row (128 cells) */
#define ATTR_TEXT  0x61        /* white on blue, as the console */
#define ATTR_REV   0x16        /* blue on white: status line, cursor */

static uint8_t saved_video, saved_hscale, saved_vscale;
static uint8_t saved_config, saved_mapbase;
static uint16_t saved_hscroll, saved_vscroll;

static uint32_t cell(uint8_t x, uint8_t y) { return ED_MAP + (uint32_t)y * ED_STRIDE + 2u * x; }

/* the editor screen is showing (console.c brings the console back when
   Logo prints or reads a key while F1/F7/F8/F9 left it up) */
uint8_t ed_up;

void ed_screen(bool on)
{
    if (on == ed_up)   /* up already (back from F7...), or down already */
        return;
    ed_up = on;
    VERA.control = 0;   /* DCSEL 0: video, scales */
    if (on) {
        saved_video = VERA.display.video;
        saved_hscale = VERA.display.hscale;
        saved_vscale = VERA.display.vscale;
        saved_config = VERA.layer1.config;
        saved_mapbase = VERA.layer1.mapbase;
        saved_hscroll = VERA.layer1.hscroll;
        saved_vscroll = VERA.layer1.vscroll;
        for (uint8_t y = 0; y < ED_ROWS; ++y)
            ed_row(y, 0, 0, false);   /* n = 0: s is not read */
        /* map 128 x 64 (bits 4-5: width 128, 6-7: height 64), text mode
           as before (low bits) */
        VERA.layer1.config = (uint8_t)((1 << 6) | (2 << 4) | (saved_config & 0x0F));
        VERA.layer1.mapbase = (uint8_t)(ED_MAP >> 9);
        VERA.layer1.hscroll = 0;
        VERA.layer1.vscroll = 0;
        VERA.display.hscale = 128;
        VERA.display.vscale = 128;
        /* layer 1 only, no sprites; keep the output mode (bits 0-3) */
        VERA.display.video = (uint8_t)((saved_video & 0x0F) | 0x20);
    } else {
        VERA.layer1.config = saved_config;
        VERA.layer1.mapbase = saved_mapbase;
        VERA.layer1.hscroll = saved_hscroll;
        VERA.layer1.vscroll = saved_vscroll;
        VERA.display.hscale = saved_hscale;
        VERA.display.vscale = saved_vscale;
        VERA.display.video = saved_video;
    }
}

void ed_row(uint8_t y, const char *s, uint8_t n, bool reverse)
{
    uint8_t attr = reverse ? ATTR_REV : ATTR_TEXT;
    vera_addr0(cell(0, y), VERA_INC_1);
    for (uint8_t x = 0; x < ED_COLS; ++x) {
        VERA.data0 = x < n ? (uint8_t)s[x] : ' ';
        VERA.data0 = attr;
    }
}

void ed_cursor(uint8_t x, uint8_t y, bool on)
{
    vera_addr0(cell(x, y) + 1, VERA_INC_0);
    VERA.data0 = on ? ATTR_REV : ATTR_TEXT;
}
