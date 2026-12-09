/*
 * form.c — FORM num width precision: a number with a fixed number of
 * decimal places. Code bank BANK_ARITH (the maths bank is full).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank2.text" rodata = ".bank2.rodata"
#endif

#include "core/error.h"
#include "core/number.h"
#include "core/word.h"
#include "prims/prims.h"

/* decimal digits of v, backwards, into d; their count */
static uint8_t digits_of(uint32_t v, char *d)
{
    uint8_t n = 0;
    do {
        d[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    return n;
}

/* FORM num width precision: num with `precision` digits after the point
   (0 to 9), rounded (exact halves to even, as C's printf), right-aligned
   in at least `width` characters (up to 60). The whole part is printed
   as an exact integer (an integer input exactly, at any size), the
   fraction from the float. */
obj p_form(void)
{
    num n;
    if (!num_of(pargs[0], &n))
        err_bad_input(pargs[0]);
    int32_t width = arg_int(1), prec = arg_int(2);
    if (width < 0 || width > 60)
        err_bad_input(pargs[1]);
    if (prec < 0 || prec > 9)
        err_bad_input(pargs[2]);
    bool neg;
    uint32_t ip;      /* whole part */
    float frac = 0;   /* fraction, 0 <= frac < 1 */
    if (!n.isf) {
        neg = n.i < 0;
        ip = neg ? (uint32_t)0 - (uint32_t)n.i : (uint32_t)n.i;
    } else {
        neg = n.f < 0;
        float v = neg ? -n.f : n.f;
        if (!(v < 4e9f))
            err_bad_input(pargs[0]);
        ip = (uint32_t)v;
        frac = v - (float)ip;   /* exact */
    }
    uint32_t p10 = 1;
    for (int32_t i = 0; i < prec; ++i)
        p10 *= 10;
    float fv = frac * (float)p10;
    uint32_t q = (uint32_t)fv;   /* the digits after the point */
    float rest = fv - (float)q;
    bool odd = prec ? (q & 1) : (ip & 1);   /* the last digit printed */
    if (rest > 0.5f || (rest == 0.5f && odd)) {
        if (++q == p10) {
            q = 0;
            ++ip;
        }
    }

    char wd[10], fd[10];
    uint8_t nw = digits_of(ip, wd), nf = 0;
    if (prec) {
        nf = digits_of(q, fd);
        while (nf < prec)   /* leading zeros of the fraction */
            fd[nf++] = '0';
    }
    char buf[64];
    uint8_t len = (uint8_t)(nw + (prec ? nf + 1 : 0) + (neg ? 1 : 0));
    uint8_t pad = width > len ? (uint8_t)(width - len) : 0, k = 0;
    while (pad--)
        buf[k++] = ' ';
    if (neg)
        buf[k++] = '-';
    while (nw)
        buf[k++] = wd[--nw];
    if (prec) {
        buf[k++] = '.';
        while (nf)
            buf[k++] = fd[--nf];
    }
    return word_from_text(buf, k);
}
