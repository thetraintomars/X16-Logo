/* aim.c — TOWARDS and DISTANCE (Step 9): from the first told turtle to a
 * point [x y] (UCBLogo's TOWARDS) or to turtle n (ours, Tim 2026-12-17;
 * DISTANCE is LCSI's, not UCBLogo's). Code bank BANK_WHEN (17), with the
 * other Step 9 game primitives; the arctangent is bank 10's (maths.c,
 * through far.c maths_atan2).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank17.text" rodata = ".bank17.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "prims/prims.h"
#include "services/turtle.h"

float maths_atan2(float y, float x);   /* far.c: maths.c's, in radians */

#define DEG 57.2957795f   /* degrees per radian */

/* a coordinate of a point [x y], as fix16; errors name the point t */
static fix16 coord(obj x, obj t)
{
    num n;
    if (!num_of(x, &n))
        err_bad_input(t);
    float f = n.isf ? n.f : (float)n.i;
    if (!(f < 8192 && f > -8192))
        err_bad_input(t);
    return (fix16)(f * 65536.0f);
}

/* From the first told turtle to the input: a point [x y] or a turtle
   number (1-TURTLES, moving or not), as floats of turtle steps; errors
   name the input. (Positions stay fix16 integers until the end: soft
   floats are costly in code on the 6502.) */
static __attribute__((noinline)) void offset(float *dx, float *dy)
{
    obj t = pargs[0];
    fix16 tx, ty, mx, my;
    num n;
    int32_t k;
    if (num_of(t, &n)) {
        if (!num_to_int(&n, &k) || k < 1 || k > TURTLES)
            err_bad_input(t);
        turtle_pos_of((uint8_t)k, &tx, &ty);
    } else {
        if (!is_list(t) || t == NIL || cdr(t) == NIL || cdr(cdr(t)) != NIL)
            err_bad_input(t);
        tx = coord(car(t), t);
        ty = coord(car(cdr(t)), t);
    }
    turtle_pos_of(0, &mx, &my);
    *dx = (float)(tx - mx) / 65536.0f;
    *dy = (float)(ty - my) / 65536.0f;
}

/* a float as a Logo number */
static obj out(float f)
{
    num r = {true, 0, f};
    return num_make(&r);
}

/* TOWARDS [x y] or TOWARDS n: the heading to it, 0 to 360; 0 for the
   turtle's own place. A heading counts clockwise from north: 90 minus
   the maths angle of (dx, dy). */
obj p_towards(void)
{
    float dx, dy;
    offset(&dx, &dy);
    if (dx == 0 && dy == 0)
        return mkfix(0);
    float h = 90 - maths_atan2(dy, dx) * DEG;
    if (h < 0)
        h += 360;
    if (h >= 360)
        h -= 360;
    return out(h);
}

/* DISTANCE [x y] or DISTANCE n: how far it is. The square root by
   Newton's method from above (calling num_sqrt from this bank would
   make it resident: 333 bytes of low RAM). */
obj p_distance(void)
{
    float dx, dy;
    offset(&dx, &dy);
    float s = dx * dx + dy * dy, r = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
    for (uint8_t k = 0; k < 12 && r > 0; ++k)
        r = (r + s / r) * 0.5f;
    return out(r);
}
