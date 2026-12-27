/*
 * numtext.c — numbers to and from text. Runs from code bank BANK_CONTROL:
 * they are large (about 3 KB) and only needed when reading or printing
 * numbers, not for arithmetic, so they live outside low RAM. num_parse
 * and num_format in far.c are the resident entry points. The buffers
 * passed in are in low RAM (callers' buffers or the C stack).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank9.text" rodata = ".bank9.rodata"
#endif

#include <string.h>

#include "core/bank.h"
#include "core/divide.h"
#include "core/number.h"

/* ---- parsing --------------------------------------------------------- */

static inline bool isdig(char c) { return c >= '0' && c <= '9'; }

BANKED_ENTRY bool num_parse_impl(const char *s, uint8_t len, num *out)
{
    uint8_t i = 0;
    bool neg = false, isf = false, ovf = false;
    int32_t iv = 0;
    float fv = 0;
    uint8_t nd = 0;
    int16_t exp10 = 0;

    if (i < len && s[i] == '-') {
        neg = true;
        ++i;
    }
    if (i < len && (s[i] == '$' || s[i] == '%')) {
        /* $ hex (either case) and % binary, as X16 BASIC writes them
           (Tim, 2026-12-27): whole numbers of up to 32 bits, so
           $80000000-$FFFFFFFF are the negative ones, as the bitwise
           operations see them ($FFFFFFFF is -1). More bits than that,
           or another character, and the word isn't a number. */
        uint8_t shift = s[i] == '$' ? 4 : 1;
        uint32_t u = 0;
        bool any = false;
        while (++i < len) {
            uint8_t d = (uint8_t)(s[i] - '0');
            if (d > 9) {
                d = (uint8_t)((s[i] | 0x20) - 'a' + 10);   /* a-f, A-F */
                if (d < 10)
                    return false;
            }
            if ((d >> shift) || (u >> (32 - shift)))
                return false;   /* not a digit of the base, or past 32 bits */
            u = u << shift | d;
            any = true;
        }
        if (!any)
            return false;
        out->isf = false;
        out->i = (int32_t)(neg ? 0u - u : u);
        return true;
    }
    while (i < len && isdig(s[i])) {
        int8_t d = (int8_t)(s[i] - '0');
        if (!ovf) {
            if (iv > 214748364 - (d > 7))   /* (2^31 - 1 - d) / 10 */
                ovf = true;
            else
                iv = iv * 10 + d;
        }
        fv = fv * 10.0f + (float)d;
        ++nd;
        ++i;
    }
    if (i < len && s[i] == '.') {
        isf = true;
        ++i;
        while (i < len && isdig(s[i])) {
            fv = fv * 10.0f + (float)(s[i] - '0');
            --exp10;
            ++nd;
            ++i;
        }
    }
    if (nd == 0)
        return false;
    if (i < len && (s[i] == 'e' || s[i] == 'E')) {
        isf = true;
        ++i;
        bool eneg = false;
        if (i < len && (s[i] == '-' || s[i] == '+')) {
            eneg = s[i] == '-';
            ++i;
        }
        uint8_t ed = 0;
        int16_t e = 0;
        while (i < len && isdig(s[i])) {
            if (e < 100)
                e = (int16_t)(e * 10 + (s[i] - '0'));
            ++ed;
            ++i;
        }
        if (!ed)
            return false;
        exp10 = (int16_t)(exp10 + (eneg ? -e : e));
    }
    if (i != len)
        return false;

    if (!isf && !ovf) {
        out->isf = false;
        out->i = neg ? -iv : iv;
        return true;
    }
    float p = 1.0f;
    for (int16_t k = exp10 < 0 ? -exp10 : exp10; k > 0; --k)
        p *= 10.0f;
    fv = exp10 < 0 ? fv / p : fv * p;
    out->isf = true;
    out->f = neg ? -fv : fv;
    return true;
}

/* ---- formatting ------------------------------------------------------ */

static uint8_t fmt_u32(uint32_t v, char *buf)
{
    char tmp[10];
    uint8_t n = 0, len = 0;
    do {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        buf[len++] = tmp[--n];
    return len;
}

static uint8_t fmt_i32(int32_t v, char *buf)
{
    if (v < 0) {
        buf[0] = '-';
        return (uint8_t)(1 + fmt_u32((uint32_t)0 - (uint32_t)v, buf + 1));
    }
    return fmt_u32((uint32_t)v, buf);
}

static uint8_t fmt_float(float x, char *buf)
{
    uint8_t n = 0;
    if (x != x) {
        memcpy(buf, "nan", 3);
        return 3;
    }
    if (x < 0) {
        buf[n++] = '-';
        x = -x;
    }
    if (x > 3.4e38f) {
        memcpy(buf + n, "inf", 3);
        return (uint8_t)(n + 3);
    }
    if (x == 0) {
        buf[n++] = '0';
        return n;
    }
    if (x < 1e9f && x == (float)(int32_t)x)
        return (uint8_t)(n + fmt_i32((int32_t)x, buf + n));

    int8_t e = 0;
    float m = x;
    while (m >= 10.0f) {
        m /= 10.0f;
        ++e;
    }
    while (m < 1.0f) {
        m *= 10.0f;
        --e;
    }
    /* unsigned: d is never negative, and a signed divide by 10 would
       bring in __divmodsi4 (626 bytes of low RAM) for this alone */
    uint32_t d = (uint32_t)(m * 100000.0f + 0.5f);
    if (d >= 1000000) {
        d = udiv32(d, 10);
        ++e;
    }
    char dig[6];
    for (int8_t i = 5; i >= 0; --i) {
        dig[i] = (char)('0' + d % 10);
        d /= 10;
    }
    uint8_t nd = 6;
    while (nd > 1 && dig[nd - 1] == '0')
        --nd;

    if (e >= -5 && e < 6) {
        if (e < 0) {
            buf[n++] = '0';
            buf[n++] = '.';
            for (int8_t z = (int8_t)(-e - 1); z > 0; --z)
                buf[n++] = '0';
            for (uint8_t i = 0; i < nd; ++i)
                buf[n++] = dig[i];
        } else {
            for (uint8_t i = 0; i <= (uint8_t)e; ++i)
                buf[n++] = i < nd ? dig[i] : '0';
            if (nd > (uint8_t)e + 1) {
                buf[n++] = '.';
                for (uint8_t i = (uint8_t)(e + 1); i < nd; ++i)
                    buf[n++] = dig[i];
            }
        }
    } else {
        buf[n++] = dig[0];
        if (nd > 1) {
            buf[n++] = '.';
            for (uint8_t i = 1; i < nd; ++i)
                buf[n++] = dig[i];
        }
        buf[n++] = 'e';
        buf[n++] = e < 0 ? '-' : '+';
        uint8_t ae = (uint8_t)(e < 0 ? -e : e);
        if (ae < 10)
            buf[n++] = '0';
        n = (uint8_t)(n + fmt_u32(ae, buf + n));
    }
    return n;
}

BANKED_ENTRY uint8_t num_format_impl(const num *n, char *buf)
{
    uint8_t len = n->isf ? fmt_float(n->f, buf) : fmt_i32(n->i, buf);
    buf[len] = 0;
    return len;
}
