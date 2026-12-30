/* console.c — x16-kit/console: the text console, drawn straight on
 * VERA's text layer (console.h). Part of x16-kit (MIT licence; see
 * README.md). From X16 Logo's hal/x16/console.c, which builds from it.
 *
 * Instead of the KERNAL's screen editor, the console writes the text map
 * itself, so it can keep the text to a window of rows:
 *
 *   SCREEN_TEXT   all the rows, opaque
 *   SCREEN_SPLIT  the bottom SPLIT_ROWS rows, opaque; the graphics above
 *   SCREEN_FULL   the text invisible; back to SCREEN_SPLIT at the next
 *                 line read
 *
 * A sprite between the layers (z-depth 2: X16 Logo's turtle) is covered
 * by opaque text. Keys are read with GETIN (CON_GETIN) and the line is
 * edited here (con_readline): typing, Backspace, Delete, Left/Right,
 * Home/End (also Ctrl+A/Ctrl+E, for keyboards without them), Up/Down
 * for earlier lines (console_text.c con_recall, the program's
 * CON_HISTORY). All of VERA goes through console_io.h, so a PC runs it
 * too, on an array (the kit's test).
 *
 * In a test build (CON_TEST_FILE), the keys come from a file and every
 * character printed is also sent through the KERNAL (to a dummy file),
 * so x16emu -echo shows it to the tests.
 */
#include <string.h>

#include "console.h"
#include "console_io.h"
#if defined(__mos__)
#include <cbm.h>
#include <cx16.h>
#endif
#if defined(CON_LAYOUT_BANK) || defined(CON_LINEEDIT_BANK)
#include "../banks/banks.h"
#endif

uint16_t con_resume;   /* hal.h: CON_EVENT */
/* the program's turn at the prompt (CON_EVENT): its first output starts
   a new line (con_putc); lazy_x, lazy_y: where the typed line began */
static uint8_t con_lazy, lazy_x, lazy_y;

/* 40x30 with 5 rows of text under the graphics; 80x60 and 10 (con_resize:
   640x480, or 80 columns of text only) */
static uint8_t COLS = 40, SPLIT_ROWS = 5;
CON_ZP_DATA static uint8_t ROWS = 30;
static uint8_t split_n = 5;   /* SETSPLIT's rows, for 320x240 */
/* Whole-row work (clearing, colouring, copying) always does 80 cells:
   constants keep that code small, and in 40 columns the other 40 are
   off the screen in the KERNAL's 128-cell-wide map, so harmless. */
#define ROW_CELLS 80
#define ATTR_TEXT  0x61   /* white on blue (opaque) */
#define ATTR_CLEAR 0x01   /* white on colour 0 (transparent) */

static uint32_t map;      /* VRAM address of the text map */
CON_ZP static uint16_t stride;   /* bytes per map row */
static uint8_t top;       /* first row of the text window */
static uint8_t cx, cy;    /* cursor column, row (absolute) */
/* SCREEN_TEXT, SCREEN_SPLIT or SCREEN_FULL (screen_get); not static:
   code that draws without the console's help reads it (X16 Logo's
   Forth: its fast SETPIXEL leaves a text-only screen to the usual way,
   which shows the drawing, src/forth/lforth.s) */
uint8_t con_mode = SCREEN_TEXT;

static inline uint32_t cell(uint8_t x, uint8_t y) { return map + (uint32_t)y * stride + 2u * x; }
/* the same out of line, for everything but put_at (each character
   printed): LTO otherwise copies the multiply into each caller, about
   300 resident bytes in all (2026-12-30) */
__attribute__((noinline)) static uint32_t cell_at(uint8_t x, uint8_t y) { return cell(x, y); }

/* the text window's colours: white on blue, or in FULLSCREEN invisible
   (colour 0 both: the text is kept for the strip's return, and the
   layer stays on for tiles above it) */
static uint8_t text_attr(void) { return con_mode == SCREEN_FULL ? 0x00 : ATTR_TEXT; }

static void put_at(uint8_t x, uint8_t y, uint8_t ch)
{
    io_seek(cell(x, y), CON_INC_1);
    io_put(ch);
    io_put(con_mode == SCREEN_TEXT || y >= top ? text_attr() : ATTR_CLEAR);
}

/* fill rows [from, to) with spaces in the given attribute */
static __attribute__((noinline)) void clear_rows(uint8_t from, uint8_t to, uint8_t attr)
{
    for (uint8_t y = from; y < to; ++y) {
        io_seek(cell_at(0, y), CON_INC_1);
        for (uint8_t x = 0; x < ROW_CELLS; ++x) {
            io_put(' ');
            io_put(attr);
        }
    }
}

#define CON_STR_(x) #x
#define CON_STR(x) CON_STR_(x)

/* set the attribute bytes of rows [from, to), keeping the characters.
   Only a layout change uses it (screen_set, screen_split_rows,
   con_resize), so with CON_RECOLOR_BANK it goes in that bank and each
   caller reaches it through the resident stub (6 bytes for its 220);
   otherwise it is resident, shared by those callers' banks. */
#if defined(CON_RECOLOR_BANK)
#define CON_RSECT_(b) __attribute__((section(CON_STR(.bank##b.text.con_recolor)), noinline))
#define CON_RSECT(b) CON_RSECT_(b)
#define recolor_rows con_recolor_rows
CON_RSECT(CON_RECOLOR_BANK) void con_recolor_rows_b(uint8_t from, uint8_t to, uint8_t attr)
#else
static void recolor_rows(uint8_t from, uint8_t to, uint8_t attr)
#endif
{
    for (uint8_t y = from; y < to; ++y) {
        io_seek(cell_at(0, y) + 1, CON_INC_2);
        for (uint8_t x = 0; x < ROW_CELLS; ++x)
            io_put(attr);
    }
}

#if defined(CON_RECOLOR_BANK)
FARV_STUB(con_recolor_rows, (uint8_t from, uint8_t to, uint8_t attr), (from, to, attr), CON_RECOLOR_BANK,
          con_recolor_rows_b)
#endif

/* copy row `from` onto row `to` (data port 0 reads, port 1 writes) */
static void copy_row(uint8_t from, uint8_t to)
{
    io_copy(cell_at(0, from), cell_at(0, to), 2 * ROW_CELLS);
}

/* scroll the text window up one row */
static void scroll(void)
{
    /* (each row's address from the last: no multiply a row) */
    uint32_t a = cell_at(0, top);
    for (uint8_t y = top; y + 1 < ROWS; ++y) {
        io_copy(a + stride, a, 2 * ROW_CELLS);
        a += stride;
    }
    clear_rows(ROWS - 1, ROWS, text_attr());
}

static void newline(void)
{
    cx = 0;
    if (cy + 1 < ROWS)
        ++cy;
    else
        scroll();
}

/* PETSCII-style control codes from Logo text become plain characters;
   everything printable is its own screen code in ISO mode */
static void put_char(char c)
{
    if (c == '\n') {
        newline();
        return;
    }
    if (c == '\r')
        return;
    put_at(cx, cy, (uint8_t)c);
    if (++cx == COLS)
        newline();
}

/* ---- screen modes ------------------------------------------------------ */

uint8_t screen_get(void) { return con_mode; }

/* Changing the layout is rare, so its code may be in a code bank
   (CON_LAYOUT_BANK), behind the resident wrapper screen_set: resident RAM
   is the C stack's. */
#if defined(CON_LAYOUT_BANK)
#define CON_SECT_(b) __attribute__((section(CON_STR(.bank##b.text.con_layout)), noinline))
#define CON_SECT(b) CON_SECT_(b)
#define BANK15 CON_SECT(CON_LAYOUT_BANK)
#else
#define BANK15 __attribute__((noinline))
#endif

static BANK15 void screen_set_b(uint8_t m)
{
    if (m == SCREEN_FULL) {
        /* the strip's text invisible (colours 0: kept for its return);
           the layer stays on for the tiles above it (Step 9e) */
        if (con_mode != SCREEN_SPLIT)
            screen_set_b(SCREEN_SPLIT);
        con_mode = m;
        recolor_rows(top, ROWS, 0x00);
        return;
    }
    io_layers_on();
    if (con_mode == SCREEN_FULL && m == SCREEN_SPLIT) {   /* the strip back */
        con_mode = m;
        recolor_rows(top, ROWS, ATTR_TEXT);
        return;
    }
    if (m == SCREEN_TEXT) {
        /* the rows above the strip held only tiles (SPLIT cleared
           them): clear them, or the tiles' glyphs would show as text */
        if (con_mode != SCREEN_TEXT)
            clear_rows(0, top, ATTR_CLEAR);
        con_mode = m;
        top = 0;
        recolor_rows(0, ROWS, ATTR_TEXT);
        return;
    }
    /* SPLIT: move the text so the cursor row is the bottom row, then make
       everything above the strip transparent */
    uint8_t d = (uint8_t)(ROWS - 1 - cy);
    if (d) {
        for (int8_t y = ROWS - 1; y >= d; --y)
            copy_row((uint8_t)(y - d), (uint8_t)y);
        cy = ROWS - 1;
    }
    con_mode = m;
    top = ROWS - SPLIT_ROWS;
    clear_rows(0, top, ATTR_CLEAR);
    recolor_rows(top, ROWS, ATTR_TEXT);
    CON_ON_LAYOUT();   /* the graphics part is back (Logo: its tiles) */
}

#if defined(CON_LAYOUT_BANK)
FARV_STUB(screen_set, (uint8_t m), (m), CON_LAYOUT_BANK, screen_set_b)
#else
void screen_set(uint8_t m) { screen_set_b(m); }
#endif

/* SETSPLIT n (Logo's prims/screen.c): the strip gets n rows at 40 x 30,
   2n at 80 x 60. Shown already, it is laid out
   again: rows it grows into held only tiles, so they are cleared first;
   FULLSCREEN goes through SPLITSCREEN and back. */
#if defined(CON_SPLIT_SECTION)
__attribute__((section(CON_STR(CON_SPLIT_SECTION))))
#endif
void screen_split_rows(uint8_t n)
{
    split_n = n;
    SPLIT_ROWS = ROWS == 60 ? (uint8_t)(n * 2) : n;
    uint8_t m = con_mode;
    if (m == SCREEN_TEXT)
        return;
    uint8_t t = (uint8_t)(ROWS - SPLIT_ROWS);
    if (t < top)
        clear_rows(t, top, ATTR_CLEAR);
    if (m == SCREEN_FULL)
        screen_set(SCREEN_SPLIT);   /* the strip back (its colours) */
    screen_set(SCREEN_SPLIT);       /* laid out at its new height */
    if (m == SCREEN_FULL)
        screen_set(SCREEN_FULL);
}

/* 80 x 60 or 40 x 30 (a screen mode change): the text is cleared,
   MORE's page follows, the layout (TEXT, SPLIT, FULL) stays. Rare: in
   CON_RESIZE_SECTION if the program gives one. */
#if defined(CON_RESIZE_SECTION)
__attribute__((section(CON_STR(CON_RESIZE_SECTION))))
#endif
void con_resize(bool wide)
{
    COLS = wide ? 80 : 40;
    ROWS = wide ? 60 : 30;
    SPLIT_ROWS = wide ? (uint8_t)(split_n * 2) : split_n;
    con_more_cols = COLS;
    con_more_rows = (uint8_t)(ROWS - 1);
    clear_rows(0, ROWS, ATTR_CLEAR);
    cx = cy = 0;
    if (con_mode != SCREEN_TEXT)   /* FULLSCREEN too: its strip comes back */
        top = (uint8_t)(ROWS - SPLIT_ROWS);
    if (con_mode == SCREEN_SPLIT)
        screen_set(SCREEN_SPLIT);   /* the strip at the new bottom (bank 15) */
    else if (con_mode == SCREEN_TEXT)
        recolor_rows(0, ROWS, ATTR_TEXT);
    else
        CON_ON_LAYOUT();   /* FULLSCREEN: the program's (Logo: its tiles) */
}

/* ---- the text window: rows top..ROWS-1 (hal.h) ------------------------ */

void con_cell(uint8_t x, uint8_t y, uint8_t ch, uint8_t attr)
{
    io_seek(cell_at(x, y), CON_INC_1);
    io_put(ch);
    io_put(attr);
}

/* the font is at the text layer's tile base: 8 bytes a character */
void con_glyph(uint8_t c, const uint8_t rows[8])
{
    io_seek(io_font() + (uint16_t)c * 8u, CON_INC_1);
    for (uint8_t i = 0; i < 8; ++i)
        io_put(rows[i]);
}

void con_clear_text(void)
{
    con_lazy = 0;
    clear_rows(top, ROWS, text_attr());
    cx = 0;
    cy = top;
}

void con_cursor(uint8_t *x, uint8_t *y)
{
    *x = cx;
    *y = (uint8_t)(cy - top);
}

bool con_event_quiet(void)
{
    if (!con_lazy)
        return false;
    con_lazy = 0;
    cx = lazy_x;   /* the line goes on where it was */
    cy = lazy_y;
    return true;
}

bool con_set_cursor(uint16_t x, uint16_t y)
{
    if (x >= COLS || y >= (uint16_t)(ROWS - top))
        return false;
    con_lazy = 0;   /* the handler put the cursor somewhere: print there */
    cx = (uint8_t)x;
    cy = (uint8_t)(top + y);
    return true;
}

void con_init(void)
{
    map = io_map();
    stride = io_stride();
    con_mode = SCREEN_TEXT;
    top = 0;
    cx = cy = 0;
    io_layers_on();
    clear_rows(0, ROWS, ATTR_TEXT);
}

/* ---- output ------------------------------------------------------------ */

#define TEST_IN CON_TEST_IN
#define TEST_OUT CON_TEST_OUT

void con_putc(char c)
{
#if defined(CON_KERNAL_ONLY)
    /* a program with no console of its own (X16 Logo's hardware
       self-test) reports through the KERNAL, so x16emu -echo sees it */
    cbm_k_chrout(c == '\n' ? 0x0D : (uint8_t)c);
    return;
#endif
    if (CON_REDIRECT(c))   /* to a file, the editor (Logo's SAVE ...) */
        return;
    if (!con_more_pass(c))   /* MORE: paused, or stopped */
        return;
    CON_BEFORE_SCREEN();   /* (Logo: the editor's screen put away) */
    if (con_lazy) {   /* a handler at the prompt prints: its own line */
        con_lazy = 0;
        newline();
    }
    put_char(c);
#if defined(CON_TEST_FILE)
    cbm_k_chkout(TEST_OUT);
    cbm_k_chrout(c == '\n' ? 0x0D : (uint8_t)c);
    cbm_k_clrch();
#endif
}

/* ---- input ------------------------------------------------------------- */

int con_poll(void)
{
    CON_BEFORE_SCREEN();
    uint8_t c = CON_GETIN();
    if (!c)
        return -1;
    return c == 0x0D ? '\n' : c;
}

/* a frame of waiting for a key: the program's (X16 Logo, Forth: moving
   turtles' trails drawn), or the next tick of the KERNAL clock */
#if defined(CON_FRAME)
#define frame() CON_FRAME()
#elif defined(__mos__)
static void frame(void)
{
    uint8_t t = (uint8_t)cx16_k_rdtim();
    while ((uint8_t)cx16_k_rdtim() == t)
        ;
}
#else
#define frame() ((void)0)
#endif

#if !defined(CON_TEST_FILE)
int con_getc_wait(uint16_t ticks)
{
    int c;
    while ((c = con_poll()) < 0) {
        if (!ticks--)
            return CON_TIMEOUT;
        frame();
    }
    return c;
}

int con_getc(void)
{
    int c;
    while ((c = con_poll()) < 0)
        frame();
    return c;
}

/* a key waiting (the KERNAL's queue: not taken from it) */
bool con_keyp(void) { return CON_KEYP(); }
#endif

#if defined(CON_TEST_FILE)
/* Test build: input comes from the file CON_TEST_NAME instead of the
   keyboard, so the golden tests can run unattended in the emulator. */
static bool test_eof;

/* READCHAR reads the test file a character at a time, as UCBLogo reads
   its input stream: what follows on the line is read as instructions */
/* the next character of TEST.LG comes at once: no waiting */
int con_getc_wait(uint16_t ticks)
{
    (void)ticks;
    return con_getc();
}

int con_getc(void)
{
    if (test_eof)
        return -1;
    cbm_k_chkin(TEST_IN);
    uint8_t c = cbm_k_chrin();
    uint8_t st = cbm_k_readst();
    cbm_k_clrch();
    if (st & ~0x40) {   /* error: no byte */
        test_eof = true;
        return -1;
    }
    if (st & 0x40)      /* that was the last byte */
        test_eof = true;
    return c == '\r' ? '\n' : c;
}

bool con_keyp(void) { return !test_eof; }

void con_test_open(void)
{
    cbm_k_setnam(CON_TEST_NAME);
    cbm_k_setlfs(TEST_IN, 8, 2);
    if (cbm_k_open())
        test_eof = true;
    cbm_k_setnam("@:OUT.TXT,S,W");   /* only so the KERNAL sees the output */
    cbm_k_setlfs(TEST_OUT, 8, 3);
    cbm_k_open();
}

/* the test file's next line: in CON_LINEEDIT_BANK if there is one (the
   test build has no line editor there), behind con_readline below, out
   of low RAM (2026-12-29: X16 Logo's test build with Forth's core) */
#if defined(CON_LINEEDIT_BANK)
#define CON_TEST_LB_(b) __attribute__((section(CON_STR(.bank##b.text.con_testline)), noinline))
#define CON_TEST_LB(b) CON_TEST_LB_(b)
CON_TEST_LB(CON_LINEEDIT_BANK)
#endif
static int test_readline(char *buf, uint16_t max)
{
    if (test_eof)
        return -1;
    uint16_t n = 0;
    bool got_line = false, cut = false;   /* cut: a longer line, said */
    int8_t back = -1;
    cbm_k_chkin(TEST_IN);
    for (;;) {
        uint8_t c = cbm_k_chrin();
        uint8_t st = cbm_k_readst();
        if (st & ~0x40) {             /* error: no byte */
            test_eof = true;
            break;
        }
        if (c == 0x03) {              /* the STOP key, as a byte */
            cbm_k_clrch();
            return CON_STOP;
        }
        if (c == '\n' || c == '\r') {
            got_line = true;
        } else if (c == CON_KEY_UP || c == CON_KEY_DOWN) {
            n = con_recall(&back, c, buf, max, n);   /* history */
        } else if (n + 1 < max) {
            buf[n++] = (char)c;
        } else {
            cut = true;
        }
        if (st & 0x40) {              /* that was the last byte */
            test_eof = true;
            break;
        }
        if (got_line)
            break;
    }
    cbm_k_clrch();
    buf[n] = 0;
    if (test_eof && n == 0 && !got_line)
        return -1;
    return cut ? n | CON_LONG : n;   /* not echoed, like the host build reading a file */
}

__attribute__((noinline)) int con_readline(char *buf, uint16_t max)
{
#if defined(CON_LINEEDIT_BANK)
    return FAR(CON_LINEEDIT_BANK, test_readline(buf, max));
#else
    return test_readline(buf, max);
#endif
}

bool con_interactive(void) { return false; }

#else

/* ---- line editor ----------------------------------------------------- */

#define K_RETURN 0x0D
#define K_BACK   0x14
#define K_BS     0x08
#define K_LEFT   0x9D
#define K_RIGHT  0x1D
#define K_HOME   0x13
#define K_END    0x04
#define K_CTRL_A 0x01   /* start of line, as many command lines */
#define K_CTRL_E 0x05   /* end of line */
#define K_DEL    0x19   /* PS/2 Delete: the character under the cursor */
#define K_STOP   0x03

static uint8_t ex, ey;   /* screen position where the line starts */

/* screen cell of character i of the line; false if it has scrolled away */
/* The line editor's helpers and con_readline_impl may live in a code
   bank (CON_LINEEDIT_BANK), out of low RAM (X16 Logo: ~700 bytes of C
   stack room); con_readline below is the resident way in. */
#if defined(CON_LINEEDIT_BANK)
#define LINE_EDIT_(b) __attribute__((section(CON_STR(.bank##b.text.con_line))))
#define LINE_EDIT_B(b) LINE_EDIT_(b)
#define LINE_EDIT LINE_EDIT_B(CON_LINEEDIT_BANK)
#else
#define LINE_EDIT
#endif

LINE_EDIT static bool line_cell(uint16_t i, uint8_t *x, uint8_t *y)
{
    uint16_t off = ex + i;
    int16_t row = (int16_t)(ey + off / COLS);
    if (row < (int16_t)top || row >= ROWS)
        return false;
    *x = (uint8_t)(off % COLS);
    *y = (uint8_t)row;
    return true;
}

/* make room for a line of len characters (plus the cursor after it) */
LINE_EDIT static void fit_line(uint16_t len)
{
    while (ey + CON_UDIV16((uint16_t)(ex + len), COLS) >= ROWS) {
        scroll();
        --ey;
    }
}

LINE_EDIT static void show_cursor(uint16_t pos, bool on)
{
    uint8_t x, y;
    if (!line_cell(pos, &x, &y))
        return;
    uint8_t attr = con_mode == SCREEN_TEXT || y >= top ? ATTR_TEXT : ATTR_CLEAR;
    io_seek(cell_at(x, y) + 1, CON_INC_0);
    io_put(on ? (uint8_t)((attr << 4) | (attr >> 4)) : attr);
}

LINE_EDIT static void redraw(const char *buf, uint16_t from, uint16_t len)
{
    uint8_t x, y;
    for (uint16_t i = from; i <= len; ++i)
        if (line_cell(i, &x, &y))
            put_at(x, y, i < len ? (uint8_t)buf[i] : ' ');
}


LINE_EDIT __attribute__((noinline)) int con_readline_impl(char *buf, uint16_t max)
{
    /* FULLSCREEN: the picture stays whole while the prompt waits; the
       first key brings the text strip back (Tim; UCBLogo switches as
       soon as it prompts) */
    bool full = con_mode == SCREEN_FULL;
    ex = cx;
    ey = cy;
    uint16_t len = con_resume, pos = len;   /* a line WHEN interrupted: its text */
    con_resume = 0;
    int8_t back = -1;   /* Up/Down: which line of the history (con_recall) */
    bool stopped = false;
    fit_line(len);
    redraw(buf, 0, len);
    if (!full)
        show_cursor(pos, true);
    for (;;) {
        uint8_t k;
        while (!(k = CON_GETIN())) {
            frame();   /* (X16 Logo, Forth: moving turtles' trails drawn) */
            if (CON_PROMPT_EVENT()) {
                /* the program's turn (Logo: a WHEN handler fired): keep
                   the text; the cursor at its end, and a new line for
                   its output only if it prints (con_putc; the program
                   calls again after, with con_event_quiet) */
                show_cursor(pos, false);
                uint16_t end = ex + len;
                cy = (uint8_t)(ey + end / COLS);
                cx = (uint8_t)(end % COLS);
                lazy_x = ex;
                lazy_y = ey;
                con_lazy = 1;
                con_resume = len;
                return CON_EVENT;
            }
        }
        if (full) {
            full = false;
            screen_set(SCREEN_SPLIT);
        }
        show_cursor(pos, false);
        if (k == K_RETURN) {
            break;
        } else if (k == K_BACK || k == K_BS) {
            if (pos) {
                memmove(buf + pos - 1, buf + pos, len - pos);
                --pos;
                --len;
                redraw(buf, pos, len);
            }
        } else if (k == K_LEFT) {
            if (pos)
                --pos;
        } else if (k == K_RIGHT) {
            if (pos < len)
                ++pos;
        } else if (k == K_HOME || k == K_CTRL_A) {
            pos = 0;
        } else if (k == K_END || k == K_CTRL_E) {
            pos = len;
        } else if (k == K_DEL) {
            if (pos < len) {
                memmove(buf + pos, buf + pos + 1, len - pos - 1);
                --len;
                redraw(buf, pos, len);
            }
        } else if (k == CON_KEY_UP || k == CON_KEY_DOWN) {
            uint16_t old = len;
            len = con_recall(&back, k, buf, max, len);
            pos = len;
            fit_line(len);
            redraw(buf, 0, len);
            uint8_t x, y;
            for (uint16_t i = len + 1; i <= old; ++i)   /* the longer line's rest */
                if (line_cell(i, &x, &y))
                    put_at(x, y, ' ');
        } else if (k == K_STOP) {
            len = pos = 0;   /* abandon the line (Logo: at an empty
                                prompt it also stops handlers and turtles) */
            stopped = true;
            break;
        } else if ((k >= 0x20 && k < 0x7F) || k >= 0xA0) {
            if (len + 1 < max) {
                memmove(buf + pos + 1, buf + pos, len - pos);
                buf[pos] = (char)k;
                ++len;
                fit_line(len);
                redraw(buf, pos, len);
                ++pos;
            }
        }
        show_cursor(pos, true);
    }
    /* leave the cursor on the line after the input */
    uint16_t end = ex + len;
    cy = (uint8_t)(ey + end / COLS);
    cx = (uint8_t)(end % COLS);
    newline();
    buf[len] = 0;
    return stopped ? CON_STOP : len;
}

/* a C wrapper, not a FAR_STUB: link-time optimisation passes its
   constant inputs on into the target, which a stub would stop */
__attribute__((noinline)) int con_readline(char *buf, uint16_t max)
{
#if defined(CON_LINEEDIT_BANK)
    return FAR(CON_LINEEDIT_BANK, con_readline_impl(buf, max));
#else
    return con_readline_impl(buf, max);
#endif
}

bool con_interactive(void) { return true; }
#endif
