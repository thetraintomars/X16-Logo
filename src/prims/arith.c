/* arith.c — arithmetic primitives. Integers stay exact; overflow and
   fractions become floats. Runs from code bank BANK_ARITH. */
#if defined(HAL_X16)
#pragma clang section text = ".bank2.text" rodata = ".bank2.rodata"
#endif

#include "core/error.h"
#include "core/number.h"
#include "prims/prims.h"

static void arg_num(uint8_t i, num *n)
{
    if (!num_of(pargs[i], n))
        err_bad_input(pargs[i]);
}

static void to_float(num *n)
{
    if (!n->isf) {
        n->f = (float)n->i;
        n->isf = true;
    }
}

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

static void mul(num *acc, num *x)
{
    if (!acc->isf && !x->isf) {
        int32_t r;
        if (!__builtin_mul_overflow(acc->i, x->i, &r)) {
            acc->i = r;
            return;
        }
    }
    to_float(acc);
    acc->f *= num_tof(x);
}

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

obj p_sum(void)
{
    num acc = {false, 0, 0}, x;
    for (uint8_t i = 0; i < pargc; ++i) {
        arg_num(i, &x);
        add(&acc, &x);
    }
    return num_make(&acc);
}

obj p_difference(void)
{
    num a, b;
    arg_num(0, &a);
    arg_num(1, &b);
    negate(&b);
    add(&a, &b);
    return num_make(&a);
}

obj p_product(void)
{
    num acc = {false, 1, 0}, x;
    for (uint8_t i = 0; i < pargc; ++i) {
        arg_num(i, &x);
        mul(&acc, &x);
    }
    return num_make(&acc);
}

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
    if (!a.isf && !b.isf && !(a.i == INT32_MIN && b.i == -1) && a.i % b.i == 0) {
        a.i /= b.i;
        return num_make(&a);
    }
    num r = {true, 0, num_tof(&a) / num_tof(&b)};
    return num_make(&r);
}

static void int_args(int32_t *a, int32_t *b)
{
    *a = arg_int(0);
    *b = arg_int(1);
    if (*b == 0)
        err_bad_value(pargs[1]);
}

obj p_remainder(void)
{
    int32_t a, b;
    int_args(&a, &b);
    return num_from_i32(b == -1 ? 0 : a % b);   /* sign of dividend */
}

obj p_modulo(void)
{
    int32_t a, b;
    int_args(&a, &b);
    int32_t r = b == -1 ? 0 : a % b;           /* sign of divisor */
    if (r != 0 && ((r < 0) != (b < 0)))
        r += b;
    return num_from_i32(r);
}

obj p_minus(void)
{
    num a;
    arg_num(0, &a);
    negate(&a);
    return num_make(&a);
}

obj p_abs(void)
{
    num a;
    arg_num(0, &a);
    if (num_tof(&a) < 0)
        negate(&a);
    return num_make(&a);
}

static float ftrunc(float f)
{
    if (f >= 2147483648.0f || f <= -2147483648.0f)
        return f;   /* already integral at this magnitude */
    return (float)(int32_t)f;
}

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

obj p_int(void)
{
    num a;
    arg_num(0, &a);
    if (!a.isf)
        return pargs[0];
    return from_integral_float(ftrunc(a.f));
}

obj p_round(void)
{
    num a;
    arg_num(0, &a);
    if (!a.isf)
        return pargs[0];
    float f = a.f < 0 ? -ftrunc(-a.f + 0.5f) : ftrunc(a.f + 0.5f);
    return from_integral_float(f);
}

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

obj p_power(void)
{
    num base, e;
    int32_t ei;
    arg_num(0, &base);
    arg_num(1, &e);
    if (!num_to_int(&e, &ei))
        err_bad_input(pargs[1]);   /* fractional powers: later */
    bool neg = ei < 0;
    uint32_t k = neg ? (uint32_t)0 - (uint32_t)ei : (uint32_t)ei;
    num acc = {false, 1, 0};
    if (neg)
        to_float(&base);
    while (k--)
        mul(&acc, &base);
    if (neg) {
        if (num_tof(&acc) == 0)
            err_bad_input(pargs[0]);
        num r = {true, 0, 1.0f / num_tof(&acc)};
        return num_make(&r);
    }
    return num_make(&acc);
}

static uint32_t rng_state = 0x2545F491u;

obj p_random(void)
{
    int32_t n = arg_int(0);
    if (n <= 0)
        err_bad_input(pargs[0]);
    /* xorshift32 */
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return num_from_i32((int32_t)(x % (uint32_t)n));
}
