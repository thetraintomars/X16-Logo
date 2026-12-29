/*
 * edit.c — x16-kit/edit's full-screen text editor (edit.h), in
 * EDIT_BANK with its screen (edit_screen.c). Part of x16-kit (MIT
 * licence; see README.md). From X16 Logo's services/editor.c, the
 * editor behind its EDIT and EDITFILE (and now X16 Forth's EDIT).
 *
 * The text is a gap buffer (edbuf.c); the cursor is always at the gap,
 * so typing and deleting cost nothing and moving the cursor moves the
 * characters it passes. The screen shows ED_ROWS - 1 lines of text from
 * `top`, scrolled sideways by `left` columns when the cursor's line is
 * long, and a status line at the bottom.
 *
 * Keys (X16 codes; the test builds read the same bytes from the input):
 *   printable    insert         Return     new line
 *   Backspace    delete left    Del        delete right
 *   arrows       move           Home/End   start/end of the line
 *                               (also Ctrl+A/Ctrl+E: not every keyboard
 *                               has Home and End, Tim)
 *   PgUp/PgDn    a screen up/down           Tab   spaces to a multiple of 2
 *                (the indent F7's EDIT.F7 uses: Tim, 2026-12-22)
 *   (in numeric order, related keys together; F2 and F10 kept: Tim,
 *   2026-12-18)
 *   F1 F7 F8 F9  help, format, load, save as: leave the editor with
 *                the key's number, for the program to act on the text
 *                and open it again with the cursor on the same line (X16
 *                Logo runs the procedure EDIT.F1 ... EDIT.F9, X16 Forth
 *                the DEFER word EDIT-F1 ... EDIT-F9)
 *   F2           save: keep the changes and leave
 *   F3           cut the cursor's line into the clipboard; again at
 *                once: add the next line too (several lines at a time)
 *   F4           copy the line and go down one; again at once: add
 *                the next line too
 *   F5           paste the clipboard's lines above the cursor's line
 *                (whole lines, nano-style; a selection with Shift may
 *                come later, Tim 2026-12-11)
 *   F6           find: the status line becomes a find bar, holding
 *                the last text looked for. Type the text; Return or
 *                Down finds the next match after the cursor, Up the one
 *                before, wrapping round the ends; Esc, F10 or F6 closes
 *                the bar and leaves the cursor on the match. Upper and
 *                lower case letters match each other.
 *   F10, Esc,    quit: throw the changes away and leave (Esc as in DOS
 *   STOP         programs; also the end of the input)
 *                Keys not there yet say so on the status line until the
 *                next key; F11 F12 say they have no use yet
 *
 * A message on the status line (a function key's, or a mistake found
 * reading the text back) goes after MSG_TICKS (3 seconds), and
 * the key list comes back (Tim).
 *
 * Only what changed is drawn again: the cursor's line after typing in
 * it, the whole screen after anything that moves lines or the view.
 */
#include "edit.h"

#if defined(EDIT_BANK)
EDIT_PLACE(EDIT_BANK)
#endif
/* an editor waits for keys: built for size, whatever the program's -O */
#pragma clang attribute push(__attribute__((minsize)), apply_to = function)

/* the keys, waiting and files: the program's hooks (edit_place.h), else
   the KERNAL's */
#if !defined(EDIT_GETKEY) || !defined(EDIT_GETKEY_WAIT) || !defined(EDIT_KEYP) || !defined(EDIT_WAIT)
#if defined(__mos__)
#include <cbm.h>
#include <cx16.h>
static uint8_t clock(void) { return (uint8_t)cx16_k_rdtim(); }
static int k_wait(uint16_t t) /* a key, or EDIT_TIMEOUT after t ticks */
{
    uint8_t last = clock();
    for (;;) {
        uint8_t c = cbm_k_getin();
        if (c)
            return c;
        uint8_t now = clock();
        if (now != last) {
            last = now;
            if (t != 0xFFFF && t-- == 0)
                return EDIT_TIMEOUT;
        }
    }
}
static bool k_waiting(void)
{
    unsigned char i;
    return cx16_k_kbdbuf_peek(&i) != 0;
}
static void k_ticks(uint16_t t)
{
    uint8_t last = clock();
    while (t) {
        uint8_t now = clock();
        if (now != last) {
            last = now;
            --t;
        }
    }
}
#else
static int k_wait(uint16_t t) { (void)t; return -1; } /* a PC: no keyboard but the program's */
static bool k_waiting(void) { return false; }
static void k_ticks(uint16_t t) { (void)t; }
#endif
#endif
#if !defined(EDIT_GETKEY)
#define EDIT_GETKEY() k_wait(0xFFFF)
#endif
#if !defined(EDIT_GETKEY_WAIT)
#define EDIT_GETKEY_WAIT(t) k_wait(t)
#endif
#if !defined(EDIT_KEYP)
#define EDIT_KEYP() k_waiting()
#endif
#if !defined(EDIT_WAIT)
#define EDIT_WAIT(t) k_ticks(t)
#endif

#define TEXT_ROWS (ED_ROWS - 1)   /* the last row is the status line */
#define MSG_TICKS (3 * 60)   /* how long a message stays */

#define K_STOP   0x03
#define K_CTRL_A 0x01   /* start of line, for keyboards without Home */
#define K_CTRL_E 0x05   /* end of line, for keyboards without End */
#define K_END    0x04
#define K_PGDN   0x02
#define K_PGUP   0x82
#define K_TAB    0x09
#define K_RETURN 0x0D
#define K_DOWN   0x11
#define K_UP     0x91
#define K_HOME   0x13
#define K_BACK   0x14
#define K_BS     0x08
#define K_DEL    0x19
#define K_ESC    0x1B
#define K_RIGHT  0x1D
#define K_LEFT   0x9D
#define K_F1     0x85
#define K_F2     0x89
#define K_F3     0x86
#define K_F4     0x8A
#define K_F5     0x87
#define K_F6     0x8B
#define K_F7     0x88
#define K_F8     0x8C
#define K_F9     0x10
#define K_F10    0x15
#define K_F11    0x16
#define K_F12    0x17

/* The status line's texts. Named arrays, not string literals: the
   compiler puts literals in resident memory whatever this file's
   section pragma says, while named constants follow it into EDIT_BANK. */
/* F1 Help joins the list when it is done (single spaces: the full list
   is close to the screen's 80 columns, Tim 2026-12-20) */
static const char st_keys[] = EDIT_KEYS;
static const char st_clipfull[] = " The clipboard is full (8 KB)";
#define FIND_MAX 40
static const char st_noroom[] = " No room to paste";
static const char st_find[] = " Find: ";
static const char st_wrapped[] = "   (wrapped round)";
static const char st_notfound[] = "   (not found)";
static const char st_findhint[] = "Esc: back to editing ";
static const char st_working[] = " Working, please wait...";
static const char st_nouse[] = " That function key has no use yet";
static const char empty[] = "";

static uint16_t top;        /* text position of the first line shown */
static uint16_t left;       /* first column shown */
static uint16_t goal;       /* column to keep when moving up and down */
static uint8_t cur_row;     /* screen row of the cursor's line */

/* character p of the text (p < length) */
static uint8_t ch(uint16_t p) { return eb_get(p < ed_gs ? p : (uint16_t)(p + ed_ge - ed_gs)); }
static uint16_t length(void) { return (uint16_t)(ed_gs + ED_SIZE - ed_ge); }

/* move the cursor one character */
static void back1(void) { eb_set(--ed_ge, eb_get(--ed_gs)); }
static void fwd1(void) { eb_set(ed_gs++, eb_get(ed_ge++)); }

static void move_to(uint16_t p)
{
    while (ed_gs > p)
        back1();
    while (ed_gs < p && ed_ge < ED_SIZE)
        fwd1();
}

static uint16_t line_start(uint16_t p)
{
    while (p > 0 && ch(p - 1) != '\n')
        --p;
    return p;
}

static uint16_t line_end(uint16_t p)
{
    uint16_t n = length();
    while (p < n && ch(p) != '\n')
        ++p;
    return p;
}

/* draw the line starting at p on screen row y; the position after it
   (past its newline) */
static uint16_t draw_line(uint8_t y, uint16_t p)
{
    char row[ED_COLS];
    uint16_t n = length(), col = 0;
    uint8_t k = 0;
    for (; p < n && ch(p) != '\n'; ++p, ++col)
        if (col >= left && k < ED_COLS)
            row[k++] = (char)ch(p);
    ed_row(y, row, k, false);
    return p < n ? (uint16_t)(p + 1) : (uint16_t)(n + 1);
}

static void draw_all(void)
{
    uint16_t p = top, n = length();
    for (uint8_t y = 0; y < TEXT_ROWS; ++y)
        p = p <= n ? draw_line(y, p) : (ed_row(y, empty, 0, false), p);
}

/* The status line: text a, then (find bar) the text looked for, then
   text b. One function with one row buffer for both uses: llvm-mos gives
   locals fixed addresses, and a second 80-byte buffer cost resident RAM. */
static uint8_t find_len;
static void draw_bar(const char *a, bool find, const char *b);
static void draw_status(const char *msg) { draw_bar(msg ? msg : st_keys, false, 0); }

/* The function keys: 0 if k isn't one; else its message for the status
   line (the saving and quitting keys are handled before this). */
static const char *fkey_message(int k)
{
    switch (k) {
    case K_F11:
    case K_F12: return st_nouse;
    }
    return 0;
}

/* ---- the clipboard (edbuf.h ED_CLIP): whole lines --------------------- */

static uint16_t clip_len;     /* bytes in the clipboard */
static bool clip_adding;      /* the last key cut or copied: add to it */

/* the cursor's line, with its newline (one added if it is the last line
   and has none), to the clipboard; false if it is full */
static bool clip_line(void)
{
    uint16_t ls = line_start(ed_gs), le = line_end(ls);
    if (!clip_adding)
        clip_len = 0;
    if (clip_len + (le - ls) + 1 > ED_CLIP_SIZE - FIND_MAX)
        return false;
    for (uint16_t p = ls; p < le; ++p)
        eb_set((uint16_t)(ED_CLIP + clip_len++), ch(p));
    eb_set((uint16_t)(ED_CLIP + clip_len++), '\n');
    return true;
}

/* F3: cut the line (and its newline) */
static const char *cut_line(void)
{
    uint16_t ls = line_start(ed_gs), le = line_end(ls);
    if (ls == length())
        return 0;   /* past the last line: nothing to cut */
    if (!clip_line())
        return st_clipfull;
    move_to(ls);
    ed_ge = (uint16_t)(ed_ge + (le - ls) + (le < length() ? 1 : 0));
    if (ed_ge > ED_SIZE)
        ed_ge = ED_SIZE;
    return 0;
}

/* F4: copy the line, then go down one */
static const char *copy_line(void)
{
    if (line_start(ed_gs) == length())
        return 0;
    if (!clip_line())
        return st_clipfull;
    uint16_t le = line_end(ed_gs);
    move_to(le < length() ? (uint16_t)(le + 1) : le);
    return 0;
}

/* F5: the clipboard's lines above the cursor's line */
static const char *paste_lines(void)
{
    if (ed_ge - ed_gs <= clip_len)
        return st_noroom;
    uint16_t at = line_start(ed_gs), back = (uint16_t)(ed_gs - at);
    move_to(at);
    for (uint16_t i = 0; i < clip_len; ++i)
        eb_set(ed_gs++, eb_get((uint16_t)(ED_CLIP + i)));
    move_to((uint16_t)(ed_gs + back));   /* back where the cursor was */
    return 0;
}

/* ---- F6 find --------------------------------------------------------
   The text looked for is kept at the end of the clipboard's bank, so it
   costs no resident memory and is still there next time. */
#define ED_FIND ((uint16_t)(ED_CLIP + ED_CLIP_SIZE - FIND_MAX))
static uint8_t fold(uint8_t c) { return c >= 'A' && c <= 'Z' ? (uint8_t)(c | 0x20) : c; }

static bool match_at(uint16_t p, uint16_t n)
{
    if ((uint16_t)(n - p) < find_len)
        return false;
    for (uint8_t i = 0; i < find_len; ++i)
        if (fold(ch((uint16_t)(p + i))) != fold(eb_get((uint16_t)(ED_FIND + i))))
            return false;
    return true;
}

/* the next match after the cursor (dir 1) or before it (dir -1),
   wrapping round; the cursor moves there. 0, wrapped or not found. */
static const char *find_step(int8_t dir)
{
    uint16_t n = length(), p = ed_gs;
    if (!find_len || n == 0)
        return st_notfound;
    for (uint16_t i = 0; i < n; ++i) {
        p = dir > 0 ? (p + 1 < n ? (uint16_t)(p + 1) : 0) : (p ? (uint16_t)(p - 1) : (uint16_t)(n - 1));
        if (match_at(p, n)) {
            bool wrapped = dir > 0 ? p <= ed_gs : p >= ed_gs;
            move_to(p);
            return wrapped ? st_wrapped : 0;
        }
    }
    return st_notfound;
}

static void draw_bar(const char *a, bool find, const char *b)
{
    char s[ED_COLS];
    uint8_t k = 0;
    for (; *a && k < ED_COLS; ++a)
        s[k++] = *a;
    for (uint8_t i = 0; find && i < find_len && k < ED_COLS; ++i)
        s[k++] = (char)eb_get((uint16_t)(ED_FIND + i));
    for (; b && *b && k < ED_COLS; ++b)
        s[k++] = *b;
    if (find) {   /* the way out, at the right-hand end (Tim) */
        while (k < ED_COLS - (sizeof st_findhint - 1))
            s[k++] = ' ';
        for (const char *t = st_findhint; *t && k < ED_COLS; ++t)
            s[k++] = *t;
    }
    ed_row(TEXT_ROWS, s, k, true);
}

static bool place(void);

/* the find bar, until Esc, F10 or F6 */
static void find_bar(void)
{
    const char *note = 0;
    int pending = -1;
    for (;;) {
        draw_bar(st_find, true, note);
        ed_cursor((uint8_t)(ed_gs - line_start(ed_gs) - left), cur_row, true);
        int k = pending >= 0 ? pending : EDIT_GETKEY();
        pending = -1;
        ed_cursor((uint8_t)(ed_gs - line_start(ed_gs) - left), cur_row, false);
        note = 0;
        if (k < 0 || k == K_ESC || k == K_F10 || k == K_F6 || k == K_STOP)
            return;
        if (k == K_RETURN || k == '\n' || k == K_DOWN || k == K_UP) {
            note = find_step(k == K_UP ? -1 : 1);
            place();
            draw_all();
            if (k == K_UP || k == K_DOWN) {
                /* held down: about 8 matches a second, and the keys the
                   repeat queued meanwhile are dropped, so it stops when
                   the key is let go (Tim: too fast) */
                EDIT_WAIT(7);
                while (EDIT_KEYP()) {
                    int k2 = EDIT_GETKEY();
                    if (k2 != k) {
                        pending = k2;
                        break;
                    }
                }
            }
        } else if (k == K_BACK || k == K_BS) {
            if (find_len)
                --find_len;
        } else if (((k >= 0x20 && k < 0x7F) || k >= 0xA0) && find_len < FIND_MAX) {
            eb_set((uint16_t)(ED_FIND + find_len++), (uint8_t)k);
        }
    }
}

/* keep the cursor on screen: scroll up or down a line at a time, or a
   screen at a time if it went far; sideways when its column is out of
   view. true if everything must be drawn again. */
static bool place(void)
{
    uint16_t ls = line_start(ed_gs), col = (uint16_t)(ed_gs - ls);
    bool all = false;
    if (ls < top) {
        top = ls;
        all = true;
    }
    /* count rows from top to the cursor's line */
    uint8_t y = 0;
    for (uint16_t p = top; p < ls; ++p)
        if (ch(p) == '\n' && ++y >= TEXT_ROWS) {
            /* below the screen: bring the line to the bottom row */
            uint16_t t = ls;
            for (uint8_t i = 0; i < TEXT_ROWS - 1 && t > 0; ++i)
                t = line_start(t - 1);
            top = t;
            y = TEXT_ROWS - 1;
            all = true;
            break;
        }
    cur_row = y;
    if (col < left) {
        left = col;
        all = true;
    } else if (col >= left + ED_COLS) {
        left = (uint16_t)(col - ED_COLS + 1);
        all = true;
    }
    return all;
}

/* move to column `goal` of the line starting at ls (or its end) */
static void to_column(uint16_t ls)
{
    uint16_t le = line_end(ls);
    move_to((uint16_t)(ls + goal < le ? ls + goal : le));
}

static void up_lines(uint8_t n)
{
    uint16_t ls = line_start(ed_gs);
    while (n-- && ls > 0)
        ls = line_start(ls - 1);
    to_column(ls);
}

static void down_lines(uint8_t n)
{
    uint16_t ls = line_start(ed_gs), len = length();
    while (n--) {
        uint16_t le = line_end(ls);
        if (le >= len)
            break;
        ls = (uint16_t)(le + 1);
    }
    to_column(ls);
}

static uint16_t req_line;   /* the cursor's line (from 1) when F1/F7/F8 left */
static uint16_t req_col;    /* and its column (from 0), for F1 */
/* F1/F7/F8/F9 left the editor screen up while the program works (X16
   Logo's console brings its screen back if Logo prints or reads a key) */
uint8_t ed_parked;

static uint8_t ed_run(const char *msg)
{
    ed_parked = 0;   /* back from the program, or a new edit */
    ed_screen(true);
    top = left = 0;
    place();
    draw_all();
    draw_status(msg);
    uint8_t result = ED_SAVE;
    bool flash = false;
    for (;;) {
        ed_cursor((uint8_t)(ed_gs - line_start(ed_gs) - left), cur_row, true);
        int k = msg || flash ? EDIT_GETKEY_WAIT(MSG_TICKS) : EDIT_GETKEY();
        ed_cursor((uint8_t)(ed_gs - line_start(ed_gs) - left), cur_row, false);
        if (k == EDIT_TIMEOUT) {   /* the message has been up long enough */
            msg = 0;
            flash = false;
            draw_status(0);
            continue;
        }
        bool keep_goal = false, all = false;
        if (flash) {   /* a function key's message lasts one key */
            flash = false;
            msg = 0;
            draw_status(0);
        }
        if (k == K_F2)
            break;   /* save */
        if (k < 0 || k == K_ESC || k == K_F10 || k == K_STOP) {
            result = ED_QUIT;
            break;
        }
        if (k == K_F1 || k == K_F7 || k == K_F8 || k == K_F9) {   /* the program's turn */
            result = k == K_F1 ? 1 : k == K_F7 ? 7 : k == K_F8 ? 8 : 9;
            req_line = 1;
            req_col = (uint16_t)(ed_gs - line_start(ed_gs));
            for (uint16_t p = 0; p < ed_gs; ++p)
                req_line += ch(p) == '\n';
            /* the editor stays up while the program works, saying so */
            draw_status(st_working);
            ed_parked = 1;
            return result;
        }
        const char *fk = fkey_message(k);
        if (fk) {   /* until the next key */
            draw_status(fk);
            flash = true;
            continue;
        }
        bool adding = false;   /* this key cut or copied */
        switch (k) {
        case K_F6:
            find_bar();
            draw_status(0);   /* the key line again (Tim) */
            all = true;
            break;
        case K_F3:
        case K_F4:
        case K_F5: {
            const char *m = k == K_F3 ? cut_line() : k == K_F4 ? copy_line() : paste_lines();
            adding = k != K_F5;
            all = true;
            if (m) {
                draw_status(m);
                flash = true;
                adding = false;
            }
            break;
        }
        case K_LEFT:
            if (ed_gs > 0)
                back1();
            break;
        case K_RIGHT:
            if (ed_ge < ED_SIZE)
                fwd1();
            break;
        case K_UP:
            up_lines(1);
            keep_goal = true;
            break;
        case K_DOWN:
            down_lines(1);
            keep_goal = true;
            break;
        case K_PGUP:
            up_lines(TEXT_ROWS - 1);
            keep_goal = true;
            break;
        case K_PGDN:
            down_lines(TEXT_ROWS - 1);
            keep_goal = true;
            break;
        case K_HOME:
        case K_CTRL_A:
            move_to(line_start(ed_gs));
            break;
        case K_END:
        case K_CTRL_E:
            move_to(line_end(ed_gs));
            break;
        case K_BACK:
        case K_BS:
            if (ed_gs > 0) {
                all = ch(ed_gs - 1) == '\n';   /* joins two lines */
                --ed_gs;
            }
            break;
        case K_DEL:
            if (ed_ge < ED_SIZE) {
                all = eb_get(ed_ge) == '\n';
                ++ed_ge;
            }
            break;
        case K_RETURN:
        case '\n':   /* Return as the test builds' input gives it */
            if (ed_gs < ed_ge) {
                eb_set(ed_gs++, '\n');
                all = true;
            }
            break;
        case K_TAB:
            do {
                if (ed_gs < ed_ge)
                    eb_set(ed_gs++, ' ');
            } while ((ed_gs - line_start(ed_gs)) % 2 && ed_gs < ed_ge);
            break;
        default:
            if (((k >= 0x20 && k < 0x7F) || k >= 0xA0) && ed_gs < ed_ge)
                eb_set(ed_gs++, (uint8_t)k);
            break;
        }
        clip_adding = adding;
        if (!keep_goal)
            goal = (uint16_t)(ed_gs - line_start(ed_gs));
        if (place() || all) {
            draw_all();
        } else {
            draw_line(cur_row, line_start(ed_gs));
        }
        if (msg && !flash && k != K_UP && k != K_DOWN) {   /* the message goes */
            msg = 0;                              /* once you edit    */
            draw_status(0);
        }
    }
    ed_screen(false);
    return result;
}

/* the cursor's line (col: its column) when F1, F7 or F8 left the editor */
static uint16_t ed_cur_line(bool col) { return col ? req_col : req_line; }

/* .EDLINES: one more line at the cursor (the end, while filling) */
static void ed_put_line(const char *s, uint8_t n)
{
    for (uint8_t i = 0; i < n && ed_gs < ed_ge; ++i)
        eb_set(ed_gs++, (uint8_t)s[i]);
    if (ed_gs < ed_ge)
        eb_set(ed_gs++, '\n');
}

/* the cursor to the start of line n (from 1), after ed_start */
static void ed_goto_line(uint16_t n)
{
    uint16_t len = length();
    while (--n && ed_ge < ED_SIZE) {
        uint16_t le = line_end(ed_gs);
        if (le >= len)
            break;
        move_to((uint16_t)(le + 1));
    }
}

/* ---- reading the text back ---------------------------------------------
   One line at a time from the start, as a file is read. */
static uint16_t rpos;

static void ed_rewind(void) { rpos = 0; }

static int ed_readline(char *buf, uint16_t max)
{
    uint16_t n = length(), k = 0, cut = 0;
    if (rpos >= n)
        return -1;
    while (rpos < n) {
        uint8_t c = ch(rpos++);
        if (c == '\n')
            break;
        if (k + 1 < max)
            buf[k++] = (char)c;
        else
            cut = ED_LONG;   /* never cut silently: the text would be lost */
    }
    buf[k] = 0;
    return (int)(k | cut);
}

/* EDITFILE: the rest of the open file h into the text (what doesn't fit
   is dropped: ed_room then says so); lines may end "\r\n" or "\r" (a
   file from a PC), made '\n' here */
#if defined(EDIT_FGETC)
static void ed_load(int8_t h)
{
    int c;
    bool cr = false;
    while (ed_gs < ed_ge && (c = EDIT_FGETC(h)) >= 0) {
        if (c == '\n' && cr) {
            cr = false;
            continue;
        }
        cr = c == '\r';
        eb_set(ed_gs++, cr ? '\n' : (uint8_t)c);
    }
}
#else
static void ed_load(int8_t h) { (void)h; }
#endif

/* EDITFILE: the whole text into the open file h, ending with a new line;
   false if writing failed */
#if defined(EDIT_FPUTC)
static bool ed_save(int8_t h)
{
    uint16_t n = length();
    for (uint16_t p = 0; p < n; ++p)
        if (!EDIT_FPUTC(h, (char)ch(p)))
            return false;
    return n == 0 || ch(n - 1) == '\n' || EDIT_FPUTC(h, '\n');
}
#else
static bool ed_save(int8_t h) { (void)h; return false; }
#endif

/* the cursor to the start of the text (after EDIT has filled it) */
static void ed_start(void)
{
    move_to(0);
    goal = 0;
    clip_len = 0;   /* the bank may have been used since the last EDIT */
    find_len = 0;
    clip_adding = false;
}

/* room for more text: false when the buffer is (nearly) full */
static bool ed_room(void) { return ed_ge - ed_gs > 256; }

/* the one entry from other banks (edit.h) */
__attribute__((noinline)) int ed_op(uint8_t op, char *p, uint16_t n)
{
    switch (op) {
    case ED_OP_RUN: return ed_run(p);
    case ED_OP_START: ed_start(); break;
    case ED_OP_ROOM: return ed_room();
    case ED_OP_REWIND: ed_rewind(); break;
    case ED_OP_READLINE: return ed_readline(p, n);
    case ED_OP_LOAD: ed_load((int8_t)n); break;
    case ED_OP_SAVE: return ed_save((int8_t)n);
    case ED_OP_CURLINE: return (int)ed_cur_line(n);
    case ED_OP_PUTLINE: ed_put_line(p, (uint8_t)n); break;
    case ED_OP_GOTO: ed_goto_line(n); break;
    case ED_OP_SIZE: return (int)(length() + 1);   /* and a last new line */
    }
    return 0;
}

#pragma clang attribute pop
