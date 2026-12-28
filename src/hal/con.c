/* con.c — platform-independent console helpers built on con_putc(). */
#include "core/module.h"
#include "hal/hal.h"

int8_t con_output = -1;   /* see hal.h */
int8_t con_dribble = -1;  /* see hal.h */
uint32_t con_count;       /* see hal.h */

void ed_putc(char c);     /* services/edbuf.c */

#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no Logo core */
uint16_t con_recall(int8_t *back, uint8_t key, char *buf, uint16_t max, uint16_t len)
{
    if (key == CON_KEY_UP) {
        int n = con_history((uint8_t)(*back + 1), buf, max);
        if (n < 0)
            return len;   /* no older line */
        ++*back;
        return (uint16_t)n;
    }
    if (*back < 0)
        return len;       /* Down while typing a new line */
    if (*back == 0) {     /* past the newest: an empty line */
        *back = -1;
        buf[0] = 0;
        return 0;
    }
    --*back;
    return (uint16_t)con_history((uint8_t)*back, buf, max);
}
#endif

bool con_redirected(char c)
{
    if (con_output == -1) {
        if (con_dribble >= 0)
            hal_fputc(con_dribble, c);
        return false;
    }
    if (con_output == CON_TO_COUNT)
        ++con_count;
    else
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no editor */
    if (con_output == CON_TO_EDITOR)
        ed_putc(c);
    else
#endif
        hal_fputc(con_output, c);   /* a failure: hal_fclose reports it */
    return true;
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

/* ---- MORE (hal.h) ---------------------------------------------------- */

static bool more_on, more_drop, more_stop;
uint8_t con_more_cols = 40, con_more_rows = 29;   /* hal.h: the platform sets them */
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

bool con_more_pass(char c)
{
    if (!more_on)
        return true;
    if (more_drop)
        return false;
    if (more_rows >= CON_MORE_ROWS) {   /* a page full: ask */
        more_on = false;                /* the prompt itself isn't paged */
        con_puts("-- more --");
        int k = con_getc();
        con_putc('\n');
        more_on = true;
        if (k == '\r' || k == '\n') {
            more_rows = CON_MORE_ROWS - 1;   /* one line more */
        } else if (k < 0 || k == 0x03 || k == 0x1B || k == 'q' || k == 'Q') {
            more_drop = more_stop = true;    /* stop */
            return false;
        } else {
            more_rows = 0;                   /* a page more */
        }
    }
    if (c == '\n' || ++more_col >= CON_MORE_COLS) {
        ++more_rows;
        more_col = 0;
    }
    return true;
}

#if !defined(LOGO_SELFTEST)
/* x16-kit/gfx's GFX_MODE_ALLOWED (src/gfx_config.h), on both platforms:
   with the 640x480 module left out (core/module.h) the screen is always
   320x240: SETRES 640 gives its error, LORES only clears the drawing.
   Resident, as gfx_set_mode calls it. */
bool logo_gfx_allowed(uint8_t m)
{
    if (mod_out & MOD_HIRES) {
        if (m == GFX_HIRES)
            module_missing(MOD_HIRES);
        return false;
    }
    return true;
}
#endif
