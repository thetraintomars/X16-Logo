/*
 * scrunch.c — SETSCRUNCH and SCRUNCH. Code bank BANK_EXTRA (20); the
 * primitives and conversions are reached through resident wrappers
 * (far.c), as the table's bank field can't name bank 20.
 *
 * As in UCBLogo, turtles keep their positions in screen units: turtle
 * steps times the factors (x across, y up). Steps going in (FORWARD,
 * SETPOS, SETSPEED, SETVELOCITY ...) are multiplied, positions and
 * velocities coming out (POS, XCOR, TOWARDS, MOUSEPOS, VELOCITY ...)
 * divided, so programs see turtle steps throughout and drawing, WRAP,
 * FENCE and moving turtles work unchanged. With the factors 1 1
 * (scrunched clear) nothing is converted.
 *
 * The factors are floats: the soft-float helpers are resident, so each
 * use is only a call.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank20.text" rodata = ".bank20.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "services/turtle.h"

uint8_t scrunched;   /* resident: tested before every conversion */
fix16 sc_xy[2];      /* resident: the pair scrunch_op converts */

#if defined(HAL_X16)
#define BANK20_DATA __attribute__((section(".bank20.data")))   /* not resident RAM */
#else
#define BANK20_DATA
#endif

static float sc[2] BANK20_DATA = {1.0f, 1.0f};

/* SC_IN: times the factors; SC_OUT, SC_PIX: divided (SC_PIX on whole
   pixels); rounded, and kept within the fix16 range */
BANKED_ENTRY void scrunch_op_impl(uint8_t op)
{
    for (uint8_t i = 0; i < 2; ++i) {
        float v = (float)sc_xy[i];
        if (op == SC_PIX)
            v *= 65536.0f;
        v = op == SC_IN ? v * sc[i] : v / sc[i];
        if (v > 2.0e9f)
            v = 2.0e9f;
        if (v < -2.0e9f)
            v = -2.0e9f;
        if (op == SC_PIX)
            v /= 65536.0f;
        sc_xy[i] = (fix16)(v < 0 ? v - 0.5f : v + 0.5f);
    }
}

/* SETSCRUNCH xscale yscale (set), SCRUNCH: [xscale yscale]. Each
   factor from 1/100 to 100: beyond, positions in screen units would
   leave the range the turtle keeps to. */
BANKED_ENTRY obj scrunch_impl(bool set)
{
    if (set) {
        float f[2];
        for (uint8_t i = 0; i < 2; ++i) {
            num n;
            if (!num_of(pargs[i], &n))
                err_bad_input(pargs[i]);
            f[i] = num_tof(&n);
            if (!(f[i] >= 0.01f && f[i] <= 100.0f))
                err_bad_input(pargs[i]);
        }
        sc[0] = f[0];
        sc[1] = f[1];
        scrunched = !(f[0] == 1.0f && f[1] == 1.0f);
        return NOVALUE;
    }
    obj l = cons(num_from_float(sc[1]), NIL);
    PROTECT(l);
    obj x = num_from_float(sc[0]);
    UNPROTECT(1);
    return cons(x, l);
}

/* MOUSEPOS, CLICKPOS (prims/input.c): pixel (px, py) as [x y] in turtle
   steps from the centre */
BANKED_ENTRY obj pixel_pos_impl(int16_t px, int16_t py)
{
    sc_xy[0] = px - (int16_t)(gfx_width() / 2);
    sc_xy[1] = (int16_t)(gfx_height() / 2) - py;
    if (scrunched)   /* SETSCRUNCH: back to turtle steps */
        scrunch_op_impl(SC_PIX);
    /* fixnums only, so no GC worry; still one cons at a time */
    obj l = cons(mkfix((int16_t)sc_xy[1]), NIL);
    PROTECT(l);
    l = cons(mkfix((int16_t)sc_xy[0]), l);
    UNPROTECT(1);
    return l;
}

