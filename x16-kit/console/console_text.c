/* console_text.c — the console's parts that don't touch the screen,
   the same on every platform: printing strings and numbers through
   con_putc, Up and Down's history step (con_recall, over the program's
   CON_HISTORY), and MORE's pages. Part of x16-kit (MIT licence; see
   README.md). From X16 Logo's hal/con.c. */
#include "console.h"
#if defined(CON_MORE_BANK)
#include "../banks/banks.h"
#define BSTR_MORE(s) BSTR(s) /* (the prompt's text in that bank too) */
#else
#define BSTR_MORE(s) (s)
#endif

uint16_t con_recall(int8_t *back, uint8_t key, char *buf, uint16_t max, uint16_t len)
{
    (void)max;
    if (key == CON_KEY_UP) {
        int n = CON_HISTORY((uint8_t)(*back + 1), buf, max);
        if (n < 0)
            return len; /* no older line */
        ++*back;
        return (uint16_t)n;
    }
    if (*back < 0)
        return len; /* Down while typing a new line */
    if (*back == 0) { /* past the newest: an empty line */
        *back = -1;
        buf[0] = 0;
        return 0;
    }
    --*back;
    return (uint16_t)CON_HISTORY((uint8_t)*back, buf, max);
}

void con_puts(const char *s)
{
    while (*s)
        con_putc(*s++);
}

void con_putu(uint16_t v)
{
    char buf[6];
    uint8_t i = 0;
    do {
        buf[i++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (i)
        con_putc(buf[--i]);
}

void con_puthex8(uint8_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    con_putc(hex[v >> 4]);
    con_putc(hex[v & 15]);
}

/* ---- MORE ------------------------------------------------------------- */

static bool more_on, more_drop, more_stop;
uint8_t con_more_cols = 40, con_more_rows = 29; /* the console sets them (con_resize) */
static uint8_t more_rows, more_col;

void con_more_start(void)
{
    more_on = true;
    more_drop = more_stop = false;
    more_rows = more_col = 0;
}

void con_more_end(void) { more_on = more_drop = more_stop = false; }

bool con_more_stopped(void)
{
    bool s = more_stop;
    more_stop = false;
    return s;
}

/* A page full: ask, "-- more --", for one line more (Return), the
   end (Q, Esc, Ctrl+C: false), or a page more (any other key). Once a
   screenful, so with CON_MORE_BANK it goes in that bank, reached through
   a resident stub (2026-12-30: inlined into con_putc, the resident
   printing of every character, it was most of it); else resident. */
#if defined(CON_MORE_BANK)
#define CON_MSTR_(x) #x
#define CON_MSTR(x) CON_MSTR_(x)
#define CON_MSECT_(b) __attribute__((section(CON_MSTR(.bank##b.text.con_more)), noinline))
#define CON_MSECT(b) CON_MSECT_(b)
CON_MSECT(CON_MORE_BANK) bool more_ask_b(void)
#else
static bool more_ask(void)
#endif
{
    more_on = false; /* the prompt itself isn't paged */
    con_puts(BSTR_MORE("-- more --"));
    int k = con_getc();
    con_putc('\n');
    more_on = true;
    if (k == '\r' || k == '\n') {
        more_rows = (uint8_t)(con_more_rows - 1); /* one line more */
    } else if (k < 0 || k == 0x03 || k == 0x1B || k == 'q' || k == 'Q') {
        more_drop = more_stop = true; /* stop */
        return false;
    } else {
        more_rows = 0; /* a page more */
    }
    return true;
}
#if defined(CON_MORE_BANK)
FAR_STUB(bool, more_ask, (void), (), CON_MORE_BANK, more_ask_b)
#endif

bool con_more_pass(char c)
{
    if (!more_on)
        return true;
    if (more_drop)
        return false;
    if (more_rows >= con_more_rows && !more_ask()) /* a page full: ask */
        return false;
    if (c == '\n' || ++more_col >= con_more_cols) {
        ++more_rows;
        more_col = 0;
    }
    return true;
}
