/*
 * number.c — parsing, formatting and storage of numbers.
 *
 * Integers are exact to 32 bits; anything else is an IEEE single float.
 * Floats print with up to 6 significant digits, using the same code on
 * every platform so the host and X16 give identical output.
 */
#include <string.h>

#include "core/number.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/memmap.h"
#include "core/word.h"

/* a numeric word's text, for num_parse. On the X16 it shares golden
   RAM's pbuf with the printer (print.c), saving 256 bytes of low RAM:
   each holds its text only for a moment, and neither runs inside the
   other (num_of copies and parses a word at once, calling nothing that
   prints; between the printer's word copy and its last character only
   output functions run, which parse nothing: con_putc, err_putc,
   pt_putc; the MORE pager's key wait runs no WHEN handler). */
#if defined(HAL_X16)
#define numbuf ((char *)PBUF)
#else
static char numbuf[WORD_MAX + 1];
#endif

float num_tof(const num *n) { return n->isf ? n->f : (float)n->i; }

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

/* a float result past the single float's range (infinity) or not a
   number is an error, never a value: arithmetic stops there, as SQRT LN
   EXP already do, instead of an inf or nan word failing later */
obj num_from_float(float f)
{
    uint32_t u;
    memcpy(&u, &f, 4);
    if ((uint8_t)(u >> 23) == 0xFF)   /* the exponent all ones */
        err_too_big();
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
