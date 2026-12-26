/* tiles.c — DEFTILE, SETTILE, TILE, CLEARTILES (see tiles.h). Code bank
 * BANK_TILES (16), with the turtles that move by themselves: the games
 * module (phase C). The primitives' table entries are stubs in
 * BANK_WHEN (when.c) that reach tiles_dispatch through far.c tiles_op;
 * WHEN [ontile ...] reads the tiles itself (when.c tile_at).
 *
 *   DEFTILE n [r1 ... r8]      tile n (1-32): eight rows, each a picture
 *                              of 8 characters, "." or space empty, any
 *                              other set: DEFTILE 1 [..XXXX.. .X....X. ...];
 *                              or a number 0-255, bit 7 the left pixel:
 *                              decimal (60), hex after $ ($3C) or binary
 *                              after % (%00111100), as X16 BASIC writes
 *                              them (Tim, 2026-12-26: the prefix says the
 *                              base, so 00111100 is decimal, too big; a
 *                              row of four or more 0s and 1s without %
 *                              is an error that says to add one)
 *   SETTILE [col row] n        tile n in that cell (0 removes it), white
 *   (SETTILE [col row] n fg bg)   in colours fg and bg (0-15; 0 is
 *                              transparent); col 0-39, row 0-24 from the
 *                              top left
 *   TILE [col row]             the tile there (0 none)
 *   CLEARTILES                 every cell empty
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank16.text" rodata = ".bank16.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "services/motion.h"
#include "services/tiles.h"

/* is the grid on the screen: the 320x240 screen, not TEXTSCREEN (there
   the text layer is all text) */
static bool showing(void) { return gfx_width() == 320 && screen_get() != SCREEN_TEXT; }

static uint8_t tile_at_cell(uint16_t i);
BANKED_ENTRY void tiles_redraw_impl(void);

/* a number 0..max from x, else the error names `in` */
static uint8_t small(obj x, uint16_t max, obj in)
{
    num n;
    int32_t v;
    if (!num_of(x, &n) || !num_to_int(&n, &v) || v < 0 || v > max)
        err_bad_input(in);
    return (uint8_t)v;
}

/* [col row] as a cell index in the copy */
static uint16_t cell_of(obj p)
{
    if (!is_list(p) || p == NIL || cdr(p) == NIL || cdr(cdr(p)) != NIL)
        err_bad_input(p);
    uint8_t c = small(car(p), TILE_COLS - 1, p), r = small(car(cdr(p)), TILE_ROWS - 1, p);
    return (uint16_t)r * TILE_COLS + c;
}

/* cell i of the copy onto the text layer */
static void show(uint16_t i, uint8_t t, uint8_t color)
{
    uint8_t c = (uint8_t)(i % TILE_COLS), r = (uint8_t)(i / TILE_COLS);
    if (t)
        con_cell(c, r, (uint8_t)(TILE_CODE + t), color);
    else
        con_cell(c, r, ' ', 0x01);   /* empty: as the console clears */
}

/* the value of digits t[1..n-1] in base 16 or 2, if they are all
   digits of it and it is 0-255; else -1 */
static int16_t based(const char *t, uint8_t n, uint8_t base)
{
    if (n < 2 || n > (base == 16 ? 3 : 9))
        return -1;
    uint8_t v = 0;
    for (uint8_t j = 1; j < n; ++j) {
        uint8_t d = (uint8_t)(t[j] - '0');
        if (d > 9) {   /* a letter, either case: a-f are 10-15 */
            d = (uint8_t)((t[j] | 0x20) - 'a' + 10);
            if (d < 10)
                return -1;
        }
        if (d >= base)
            return -1;
        v = (uint8_t)(v * base + d);   /* (at most 2 hex or 8 binary digits) */
    }
    return v;
}

/* one row of DEFTILE as its 8 pixels (bit 7 the left); errors name the
   row, or the whole list `all` */
static uint8_t row(obj x, obj all)
{
    if (!is_wordlike(x))
        err_bad_input(all);
    uint8_t n = obj_text(x, txt_a);   /* (txt_a: prims.h's buffer) */
    if (txt_a[0] == '$' || txt_a[0] == '%') {
        int16_t v = based(txt_a, n, txt_a[0] == '$' ? 16 : 2);
        if (v < 0)
            err_bad_input(x);
        return (uint8_t)v;
    }
    num v;
    if (num_of(x, &v)) {
        uint8_t j = 0;
        while (j < n && (txt_a[j] == '0' || txt_a[j] == '1'))
            ++j;
        if (j == n && n >= 4) {   /* binary without its %: say so */
            err_begin();
            err_prim_name();
            err_str(BSTR(" doesn't like "));
            err_obj(x);
            err_str(BSTR(" as input: binary needs %, as in %"));
            err_obj(x);
            err_throw();
        }
        return small(x, 255, all);
    }
    if (n != 8)   /* a picture: "..XXXX.." */
        err_bad_input(all);
    uint8_t b = 0;
    for (uint8_t j = 0; j < 8; ++j)
        b = (uint8_t)(b << 1 | (txt_a[j] != '.' && txt_a[j] != ' '));
    return b;
}

static obj deftile(void)
{
    uint8_t n = small(pargs[0], TILES, pargs[0]);
    if (!n)
        err_bad_input(pargs[0]);
    obj l = pargs[1];
    uint8_t rows[8], k = 0;
    for (; is_cons(l); l = cdr(l), ++k) {
        if (k == 8)
            err_bad_input(pargs[1]);
        rows[k] = row(car(l), pargs[1]);
    }
    if (k != 8 || l != NIL)
        err_bad_input(pargs[1]);
    con_glyph((uint8_t)(TILE_CODE + n), rows);
    return NOVALUE;
}

static obj settile(void)
{
    uint16_t i = cell_of(pargs[0]);
    uint8_t t = small(pargs[1], TILES, pargs[1]);
    uint8_t fg = pargc > 2 ? small(pargs[2], 15, pargs[2]) : 1;
    uint8_t bg = pargc > 3 ? small(pargs[3], 15, pargs[3]) : 0;
    uint8_t color = (uint8_t)(bg << 4 | fg);
    if (!t)
        color = 0;
    mt_xfer(0xFF, TS_TILE + i, 1, &t, MT_WRITE);
    mt_xfer(0xFF, TS_COLOR + i, 1, &color, MT_WRITE);
    if (showing())
        show(i, t, color);
    return NOVALUE;
}

static uint8_t tile_at_cell(uint16_t i)
{
    uint8_t t;
    mt_xfer(0xFF, TS_TILE + i, 1, &t, MT_READ);
    return t;
}

static obj cleartiles(void)
{
    for (uint16_t at = TS_TILE; at < TS_END; at += 200)
        mt_xfer(0xFF, at, 200, 0, MT_ZERO);
    tiles_redraw_impl();
    return NOVALUE;
}

/* The grid from the copy onto the text layer: when it comes back (the
   console, after TEXTSCREEN or the 640x480 mode) or was cleared. Empty
   cells too, so leftovers go. Nothing while it isn't showing. */
BANKED_ENTRY void tiles_redraw_impl(void)
{
    if (!showing())
        return;
    for (uint16_t i = 0; i < TILE_COLS * TILE_ROWS; ++i) {
        uint8_t t, color;
        mt_xfer(0xFF, TS_TILE + i, 1, &t, MT_READ);
        mt_xfer(0xFF, TS_COLOR + i, 1, &color, MT_READ);
        show(i, t, color);
    }
}

/* the four primitives, by tiles.h's TOP_* (far.c tiles_op, from the
   stubs in when.c) */
BANKED_ENTRY obj tiles_dispatch(uint8_t op)
{
    switch (op) {
    case TOP_DEFTILE: return deftile();
    case TOP_SETTILE: return settile();
    case TOP_TILE: return mkfix(tile_at_cell(cell_of(pargs[0])));
    default: return cleartiles();
    }
}
