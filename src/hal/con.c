/* con.c — platform-independent console helpers built on con_putc(). */
#include "hal/hal.h"

int8_t con_output = -1;   /* see hal.h */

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
