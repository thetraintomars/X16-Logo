/* arith.c — arithmetic primitives. Integers stay exact; overflow and
   fractions become floats. Runs from code bank BANK_ARITH. */
#if defined(HAL_X16)
#pragma clang section text = ".bank2.text" rodata = ".bank2.rodata"
#endif

#include "core/bank.h"
#include "core/divide.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "prims/prims.h"

/* input i as a number (a numeric word too), else "doesn't like" */
static void arg_num(uint8_t i, num *n)
{
    if (!num_of(pargs[i], n))
        err_bad_input(pargs[i]);
}

/* the number of bits in v (0 for 0): whole bytes first, as shifting
   32 bits one place at a time is slow on the 6502 */
static uint8_t bit_length(uint32_t v)
{
    uint8_t n = 0;
    for (; v > 0xFF; v >>= 8)
        n += 8;
    for (uint8_t b = (uint8_t)v; b; b >>= 1)
        ++n;
    return n;
}

/* number.h. Not __builtin_mul_overflow: on the 6502 that is a 64-bit
   multiply (__muldi3, 248 bytes of low RAM) and about 230 bytes in
   each caller. Inputs of 16 bits (most) take one 32-bit multiply.
   Larger ones go by their lengths in bits: up to 32 together, the
   32-bit product is exact and only needs comparing with the limit; 34
   or more, it is 2^32 or more; just 33 (rare) needs a divide. */
BANKED_ENTRY bool num_mul_overflow(int32_t a, int32_t b, int32_t *r)
{
    if (a == (int16_t)a && b == (int16_t)b) {   /* |a * b| <= 2^30 */
        *r = a * b;
        return false;
    }
    bool neg = (a < 0) != (b < 0);
    uint32_t ua = a < 0 ? (uint32_t)0 - (uint32_t)a : (uint32_t)a;
    uint32_t ub = b < 0 ? (uint32_t)0 - (uint32_t)b : (uint32_t)b;
    uint32_t limit = neg ? 0x80000000u : 0x7FFFFFFFu;
    uint8_t len = (uint8_t)(bit_length(ua) + bit_length(ub));
    if (len > 33 || (len == 33 && ub > udiv32(limit, ua)))
        return true;
    uint32_t p = ua * ub;
    if (p > limit)
        return true;
    *r = neg ? (int32_t)((uint32_t)0 - p) : (int32_t)p;
    return false;
}

/* make n a float (keeping its value) */
static void to_float(num *n)
{
    if (!n->isf) {
        n->f = (float)n->i;
        n->isf = true;
    }
}

/* acc += x: exact while both are integers and the sum fits in 32 bits,
   else in floats */
static void add(num *acc, num *x)
{
    if (!acc->isf && !x->isf) {
        int32_t r;
        if (!__builtin_add_overflow(acc->i, x->i, &r)) {
            acc->i = r;
            return;
        }
    }
    to_float(acc);
    acc->f += num_tof(x);
}

/* acc *= x, exact or float as add() */
static void mul(num *acc, num *x)
{
    if (!acc->isf && !x->isf) {
        int32_t r;
        if (!num_mul_overflow(acc->i, x->i, &r)) {
            acc->i = r;
            return;
        }
    }
    to_float(acc);
    acc->f *= num_tof(x);
}

/* n = -n; -2^31 has no 32-bit negative, so it becomes the float 2^31 */
static void negate(num *n)
{
    if (n->isf)
        n->f = -n->f;
    else if (n->i == INT32_MIN) {
        n->isf = true;
        n->f = 2147483648.0f;
    } else
        n->i = -n->i;
}

/* SUM (and +): any number of inputs, 0 with none ((SUM)) */
obj p_sum(void)
{
    num acc = {false, 0, 0}, x;
    for (uint8_t i = 0; i < pargc; ++i) {
        arg_num(i, &x);
        add(&acc, &x);
    }
    return num_make(&acc);
}

/* DIFFERENCE (and -): a + (-b), so overflow turns to float as add() */
obj p_difference(void)
{
    num a, b;
    arg_num(0, &a);
    arg_num(1, &b);
    negate(&b);
    add(&a, &b);
    return num_make(&a);
}

/* PRODUCT (and *): any number of inputs, 1 with none */
obj p_product(void)
{
    num acc = {false, 1, 0}, x;
    for (uint8_t i = 0; i < pargc; ++i) {
        arg_num(i, &x);
        mul(&acc, &x);
    }
    return num_make(&acc);
}

/* QUOTIENT (and /): exact when the division is (6 / 3 is 2), else a
   float (7 / 2 is 3.5); one input gives 1 / x. Dividing by 0 is an
   error (code 4). */
obj p_quotient(void)
{
    num a, b;
    if (pargc == 1) {
        a.isf = false;
        a.i = 1;
        arg_num(0, &b);
    } else {
        arg_num(0, &a);
        arg_num(1, &b);
    }
    if (num_tof(&b) == 0)
        err_bad_value(pargs[pargc - 1]);
    if (!a.isf && !b.isf && !(a.i == INT32_MIN && b.i == -1) && smod32(a.i, b.i) == 0) {
        a.i = sdiv32(a.i, b.i);
        return num_make(&a);
    }
    num r = {true, 0, num_tof(&a) / num_tof(&b)};
    return num_make(&r);
}

/* REMAINDER and MODULO: two integer inputs, the second not 0 */
static void int_args(int32_t *a, int32_t *b)
{
    *a = arg_int(0);
    *b = arg_int(1);
    if (*b == 0)
        err_bad_value(pargs[1]);
}

/* REMAINDER a b: the sign of a, as C's % (smod32 gives 0 for b = -1,
   where C's INT32_MIN % -1 overflows). */
obj p_remainder(void)
{
    int32_t a, b;
    int_args(&a, &b);
    return num_from_i32(smod32(a, b));   /* sign of dividend */
}

/* MODULO a b: the sign of b (UCBLogo), so MODULO -7 3 is 2 */
obj p_modulo(void)
{
    int32_t a, b;
    int_args(&a, &b);
    int32_t r = smod32(a, b);   /* sign of dividend; then of divisor */
    if (r != 0 && ((r < 0) != (b < 0)))
        r += b;
    return num_from_i32(r);
}

/* MINUS x (and - written before a number): -x */
obj p_minus(void)
{
    num a;
    arg_num(0, &a);
    negate(&a);
    return num_make(&a);
}

/* ABS x: not in UCBLogo's primitives (a library procedure there) */
obj p_abs(void)
{
    num a;
    arg_num(0, &a);
    if (num_tof(&a) < 0)
        negate(&a);
    return num_make(&a);
}

/* f with its fraction dropped, towards 0; floats of 2^31 and more have
   no fraction to drop */
static float ftrunc(float f)
{
    if (f >= 2147483648.0f || f <= -2147483648.0f)
        return f;   /* already integral at this magnitude */
    return (float)(int32_t)f;
}

/* a whole-valued float as an integer when it fits in 32 bits (INT 3.7
   is the integer 3), else kept as a float */
static obj from_integral_float(float f)
{
    num r;
    if (f >= -2147483648.0f && f < 2147483648.0f) {
        r.isf = false;
        r.i = (int32_t)f;
    } else {
        r.isf = true;
        r.f = f;
    }
    return num_make(&r);
}

/* INT x: x with its fraction dropped, towards 0 */
obj p_int(void)
{
    num a;
    arg_num(0, &a);
    if (!a.isf)
        return pargs[0];
    return from_integral_float(ftrunc(a.f));
}

/* ROUND x: the nearest integer, halves away from 0 (ROUND -2.5 is -3) */
obj p_round(void)
{
    num a;
    arg_num(0, &a);
    if (!a.isf)
        return pargs[0];
    float f = a.f < 0 ? -ftrunc(-a.f + 0.5f) : ftrunc(a.f + 0.5f);
    return from_integral_float(f);
}

/* SQRT x: always a float; negative x is an error */
obj p_sqrt(void)
{
    num a;
    arg_num(0, &a);
    float f = num_tof(&a);
    if (f < 0)
        err_bad_input(pargs[0]);
    num r = {true, 0, num_sqrt(f)};
    return num_make(&r);
}

/* RANDOM's generator: xorshift32 (Marsaglia), small and fast on the
   6502; the same sequence every run, or after RERANDOM */
uint32_t rng_state = 0x2545F491u;   /* RERANDOM (bits.c) too */

/* RANDOM n: an integer from 0 to n-1; (RANDOM start end) one from start
   to end (x % n: very slightly uneven for large n) */
obj p_random(void)
{
    int32_t n = arg_int(0), base = 0;
    if (pargc == 2) {   /* (RANDOM start end): start to end, as UCBLogo */
        base = n;
        int32_t end = arg_int(1);
        if (end <= base || end - base >= 0x7FFFFFFF)
            err_bad_input(cons(pargs[0], cons(pargs[1], NIL)));
        n = end - base + 1;
    }
    if (n <= 0)
        err_bad_input(pargs[0]);
    /* xorshift32 */
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return num_from_i32(base + (int32_t)umod32(x, (uint32_t)n));
}

