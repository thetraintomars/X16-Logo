/* con.c — platform-independent console helpers built on con_putc(). */
#include "hal/hal.h"

int8_t con_output = -1;   /* see hal.h */

void ed_putc(char c);     /* services/edbuf.c */

bool con_redirected(char c)
{
    if (con_output == -1)
        return false;
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no editor */
    if (con_output == CON_TO_EDITOR)
        ed_putc(c);
    else
#endif
        hal_fputc(con_output, c);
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
