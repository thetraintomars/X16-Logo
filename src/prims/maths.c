/*
 * maths.c — SIN COS ARCTAN (in degrees) and their RAD forms, EXP LN
 * LOG10, POWER. Code bank BANK_MATHS: on the 6502 each float
 * operation is a library call costing about 30 bytes of operand moves,
 * so this takes most of a bank of its own.
 *
 * llvm-mos has no maths library, so these are written here for Logo's
 * single-precision floats (about 7 significant digits; Logo prints 6):
 * each reduces its input to a small range, where a short series is
 * accurate to a few units in the last place, then undoes the reduction.
 * The series are evaluated by one loop over tables of coefficients
 * (poly), which is much smaller than writing each out.
 * Angles are reduced by whole quarter turns, exactly in degrees, so SIN
 * 180 and COS 90 are 0.
 *
 * Results a float can't hold (LN 0, EXP 1000, a fractional power of a
 * negative number) are errors here; UCBLogo outputs inf or nan.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank10.text" rodata = ".bank10.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/number.h"
#include "core/word.h"
#include "prims/prims.h"

#define PI      3.14159265f
#define RAD     0.0174532925f    /* radians per degree */
#define DEG     57.2957795f      /* degrees per radian */
#define LN2_HI  0.693145751953125f   /* ln 2 in two parts: HI has few  */
#define LN2_LO  1.42860677e-06f      /* bits, so k * LN2_HI is exact   */
#define INV_LN2 1.44269504f
#define LN10    2.30258509f
#define SQRT3   1.73205081f
#define TAN15   0.267949192f     /* tan 15 degrees */

typedef union {
    float f;
    uint32_t u;
} fbits;

static float arg_float(uint8_t i)
{
    num n;
    if (!num_of(pargs[i], &n))
        err_bad_input(pargs[i]);
    return num_tof(&n);
}

static obj out(float f)
{
    num r = {true, 0, f};
    return num_make(&r);
}

/* c[0] + c[1] x + ... + c[n-1] x^(n-1), by Horner's rule */
static float poly(float x, const float *c, uint8_t n)
{
    float r = c[--n];
    while (n)
        r = r * x + c[--n];
    return r;
}

/* ---- sine and cosine ---------------------------------------------------- */

/* sin x and cos x for |x| <= pi/4 (Taylor series; the first term left
   out is below 2e-9 there) */
static const float sin_c[] = {1, -1.0f / 6, 1.0f / 120, -1.0f / 5040, 1.0f / 362880};
static const float cos_c[] = {1, -0.5f, 1.0f / 24, -1.0f / 720, 1.0f / 40320};
static float sin_r(float x) { return x * poly(x * x, sin_c, 5); }
static float cos_r(float x) { return poly(x * x, cos_c, 5); }

/* sin(r + q * 90 degrees), |r| <= pi/4 radians */
static float sin_q(float r, uint8_t q)
{
    float v = (q & 1) ? cos_r(r) : sin_r(r);
    if (v == 0)
        return 0;   /* not -0 */
    return (q & 2) ? -v : v;
}

/* nearest integer to x (|x| < 2^31) */
static int32_t nearest(float x) { return (int32_t)(x < 0 ? x - 0.5f : x + 0.5f); }

/* d degrees = r + k * 90 with |r| <= 45: d - 90k is exact (a float
   difference smaller than both), so angles near multiples of 90 keep
   all their digits and SIN 180, COS 90 are 0. sin of it is sin_q(r, k),
   cos is sin_q(r, k + 1). */
static float deg_trig(bool cosine)
{
    float d = arg_float(0);
    if (d > 1e9f || d < -1e9f)   /* past what k can count */
        err_bad_input(pargs[0]);
    int32_t k = nearest(d * (1.0f / 90));
    float r = d - 90.0f * (float)k;
    return sin_q(r * RAD, (uint8_t)((k + cosine) & 3));
}

/* the same in radians: x = r + k pi/2, with pi/2 in two parts (HI has
   few bits, so k * HI is exact) to keep r's digits */
#define PIO2_HI 1.5703125f
#define PIO2_LO 4.83826794e-4f
static float rad_trig(bool cosine)
{
    float x = arg_float(0);
    if (x > 1e7f || x < -1e7f)
        err_bad_input(pargs[0]);
    int32_t k = nearest(x * (2 / PI));
    float r = (x - (float)k * PIO2_HI) - (float)k * PIO2_LO;
    return sin_q(r, (uint8_t)((k + cosine) & 3));
}

obj p_sin(void) { return out(deg_trig(false)); }
obj p_cos(void) { return out(deg_trig(true)); }
obj p_radsin(void) { return out(rad_trig(false)); }
obj p_radcos(void) { return out(rad_trig(true)); }

/* ---- arctangent --------------------------------------------------------- */

/* arctan t in radians: for t > 1 it is pi/2 - arctan(1/t); above
   tan 15 degrees, arctan t = 30 degrees + arctan((t sqrt 3 - 1) /
   (t + sqrt 3)); then |t| <= 0.268 and the series is good to 5e-8 */
static const float atan_c[] = {1, -1.0f / 3, 1.0f / 5, -1.0f / 7, 1.0f / 9};
static float atan_r(float t)
{
    bool neg = t < 0;
    if (neg)
        t = -t;
    bool inv = t > 1;
    if (inv)
        t = 1 / t;
    bool shift = t > TAN15;
    if (shift)
        t = (t * SQRT3 - 1) / (t + SQRT3);
    float r = t * poly(t * t, atan_c, 5);
    if (shift)
        r += PI / 6;
    if (inv)
        r = PI / 2 - r;
    return neg ? -r : r;
}

/* ARCTAN x, or (ARCTAN x y): the angle of the point (x, y) from the x
   axis, -180 to 180 (UCBLogo); the result in degrees or, scaled by
   `unit`, radians */
/* the angle of the point (x, y) from the x axis, -pi to pi radians (0
   for the origin); also TOWARDS's (prims/aim.c, through far.c) */
BANKED_ENTRY float atan2_impl(float y, float x)
{
    if (x == 0)
        return y > 0 ? PI / 2 : y < 0 ? -PI / 2 : 0;
    float a = atan_r(y / x);
    if (x < 0)
        a += y >= 0 ? PI : -PI;
    return a;
}

static obj arctan(float unit)
{
    float x = arg_float(0);
    if (pargc == 1)
        return out(atan_r(x) * unit);
    return out(atan2_impl(arg_float(1), x) * unit);
}

obj p_arctan(void) { return arctan(DEG); }
obj p_radarctan(void) { return arctan(1); }

/* ---- exponential and logarithm -------------------------------------------- */

/* e^x. x = k ln 2 + r with |r| <= ln2 / 2: e^r by its series (to 5e-9),
   then times 2^k, built directly as a float's exponent bits. Too big
   for a float: 0 for bad_input's sake (the caller reports it). */
static const float exp_c[] = {1, 1, 0.5f, 1.0f / 6, 1.0f / 24, 1.0f / 120, 1.0f / 720, 1.0f / 5040};
static float maths_exp(float x, bool *ok)
{
    *ok = true;
    if (x > 88.7f) {
        *ok = false;
        return 0;
    }
    if (x < -103.0f)
        return 0;
    float kf = x * INV_LN2;
    int16_t k = (int16_t)(kf < 0 ? kf - 0.5f : kf + 0.5f);
    float r = (x - k * LN2_HI) - k * LN2_LO;
    float p = poly(r, exp_c, 8);
    fbits s;
    if (k < -126) {   /* below the normal range: scale in two steps */
        s.u = (uint32_t)1 << 23;   /* 2^-126 */
        p *= s.f;
        k = (int16_t)(k + 126);
    }
    s.u = (uint32_t)(k + 127) << 23;   /* 2^k */
    return p * s.f;
}

/* ln x for x > 0. x = m 2^e with m in [sqrt 1/2, sqrt 2), taken from the
   float's bits; ln m = 2 atanh s, s = (m - 1)/(m + 1), |s| <= 0.172,
   by its series (to 4e-9). */
static const float ln_c[] = {1, 1.0f / 3, 1.0f / 5, 1.0f / 7, 1.0f / 9};
static float maths_ln(float x)
{
    fbits b = {x};
    int16_t e = (int16_t)((b.u >> 23) & 0xFF);
    if (e == 0) {   /* denormal: make it normal first */
        b.f = x * 8388608.0f;   /* 2^23 */
        e = (int16_t)(((b.u >> 23) & 0xFF) - 23);
    }
    e = (int16_t)(e - 127);
    b.u = (b.u & 0x7FFFFFu) | 0x3F800000u;   /* m in [1, 2) */
    float m = b.f;
    if (m > 1.41421356f) {
        m *= 0.5f;
        ++e;
    }
    float s = (m - 1) / (m + 1);
    float lm = 2 * s * poly(s * s, ln_c, 5);
    return (e * LN2_HI + lm) + e * LN2_LO;
}

obj p_exp(void)
{
    bool ok;
    float r = maths_exp(arg_float(0), &ok);
    if (!ok)
        err_bad_value(pargs[0]);
    return out(r);
}

static float positive_arg(void)
{
    float x = arg_float(0);
    if (!(x > 0))
        err_bad_value(pargs[0]);
    return x;
}

obj p_ln(void) { return out(maths_ln(positive_arg())); }
obj p_log10(void) { return out(maths_ln(positive_arg()) / LN10); }

/* ---- POWER --------------------------------------------------------------- */

/* POWER base e: e an integer: repeated multiplication (exact for
   integers); otherwise e^(e ln base) for a positive base */
obj p_power(void)
{
    num base, e;
    int32_t ei;
    if (!num_of(pargs[0], &base))
        err_bad_input(pargs[0]);
    if (!num_of(pargs[1], &e))
        err_bad_input(pargs[1]);
    if (!num_to_int(&e, &ei)) {
        float b = num_tof(&base), r = 0;
        bool ok = true;
        if (b > 0)
            r = maths_exp(num_tof(&e) * maths_ln(b), &ok);
        else if (b < 0 || num_tof(&e) < 0)   /* 0 to a positive power is 0 */
            ok = false;
        if (!ok)
            err_bad_value(pargs[0]);
        num rn = {true, 0, r};
        return num_make(&rn);
    }
    bool neg = ei < 0;
    uint32_t k = neg ? (uint32_t)0 - (uint32_t)ei : (uint32_t)ei;
    num acc = {false, 1, 0};
    if (neg) {
        base.f = num_tof(&base);
        base.isf = true;
    }
    while (k--) {   /* acc *= base, integers while they fit */
        int32_t r;
        if (!acc.isf && !base.isf && !__builtin_mul_overflow(acc.i, base.i, &r)) {
            acc.i = r;
        } else {
            acc.f = num_tof(&acc) * num_tof(&base);
            acc.isf = true;
        }
    }
    if (neg) {
        if (num_tof(&acc) == 0)
            err_bad_input(pargs[0]);
        num r = {true, 0, 1.0f / num_tof(&acc)};
        return num_make(&r);
    }
    return num_make(&acc);
}

/* ERF x: the error function, by Abramowitz and Stegun 7.1.26 (error
   below 1.5e-7, about a float's precision): for x >= 0,
   erf x = 1 - t (a1 + a2 t + ... + a5 t^4) e^-(x^2), t = 1 / (1 + p x) */
static const float erf_c[] = {0.254829592f, -0.284496736f, 1.421413741f, -1.453152027f,
                              1.061405429f};
obj p_erf(void)
{
    float x = arg_float(0), a = x < 0 ? -x : x;
    bool ok;
    float t = 1 / (1 + 0.3275911f * a);
    float r = 1 - t * poly(t, erf_c, 5) * maths_exp(-a * a, &ok);
    return out(x < 0 ? -r : r);
}
