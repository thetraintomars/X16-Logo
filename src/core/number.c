/*
 * number.c — parsing, formatting and storage of numbers.
 *
 * Integers are exact to 32 bits; anything else is an IEEE single float.
 * Floats print with up to 6 significant digits, using the same code on
 * every platform so the host and X16 give identical output.
 */
#include <string.h>

#include "core/number.h"
#include "core/heap.h"
#include "core/word.h"

static char numbuf[WORD_MAX + 1];

bool num_is_number_obj(obj o)
{
    return IS_FIX(o) || is_tag(o, T_INT) || is_tag(o, T_FLOAT);
}

bool num_of(obj o, num *out)
{
    if (IS_FIX(o)) {
        out->isf = false;
        out->i = fixval(o);
        return true;
    }
    if (!is_node(o))
        return false;
    switch (node_tag(o)) {
    case T_INT:
        out->isf = false;
        out->i = (int32_t)((uint32_t)node_a(o) | ((uint32_t)node_b(o) << 16));
        return true;
    case T_FLOAT: {
        uint32_t u = (uint32_t)node_a(o) | ((uint32_t)node_b(o) << 16);
        memcpy(&out->f, &u, 4);
        out->isf = true;
        return true;
    }
    case T_WORD: {
        uint8_t len = word_text(o, numbuf);
        return num_parse(numbuf, len, out);
    }
    default:
        return false;
    }
}

obj num_from_i32(int32_t v)
{
    if (v >= FIX_MIN && v <= FIX_MAX)
        return mkfix((int16_t)v);
    return node_new_data(T_INT, (uint16_t)(uint32_t)v, (uint16_t)((uint32_t)v >> 16));
}

obj num_from_float(float f)
{
    uint32_t u;
    memcpy(&u, &f, 4);
    return node_new_data(T_FLOAT, (uint16_t)u, (uint16_t)(u >> 16));
}

obj num_make(const num *n) { return n->isf ? num_from_float(n->f) : num_from_i32(n->i); }

bool num_to_int(const num *n, int32_t *out)
{
    if (!n->isf) {
        *out = n->i;
        return true;
    }
    if (n->f >= -2147483648.0f && n->f < 2147483648.0f && n->f == (float)(int32_t)n->f) {
        *out = (int32_t)n->f;
        return true;
    }
    return false;
}

int8_t num_cmp(const num *a, const num *b)
{
    if (!a->isf && !b->isf)
        return a->i < b->i ? -1 : a->i > b->i;
    float x = num_tof(a), y = num_tof(b);
    return x < y ? -1 : x > y;
}

float num_sqrt(float x)
{
    if (x <= 0)
        return 0;
    float g = x > 1 ? x / 2 : 1;
    for (uint8_t i = 0; i < 40; ++i) {
        float ng = 0.5f * (g + x / g);
        if (ng == g)
            break;
        g = ng;
    }
    return g;
}

/* ---- parsing --------------------------------------------------------- */

static inline bool isdig(char c) { return c >= '0' && c <= '9'; }

bool num_parse(const char *s, uint8_t len, num *out)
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
    while (i < len && isdig(s[i])) {
        int8_t d = (int8_t)(s[i] - '0');
        if (!ovf) {
            if (iv > (2147483647 - d) / 10)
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
    int32_t d = (int32_t)(m * 100000.0f + 0.5f);
    if (d >= 1000000) {
        d /= 10;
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

uint8_t num_format(const num *n, char *buf)
{
    uint8_t len = n->isf ? fmt_float(n->f, buf) : fmt_i32(n->i, buf);
    buf[len] = 0;
    return len;
}
