/* angle.c — angle inputs (RT LT SETH) past +-TURTLE_LIMIT, brought within
   one turn. Runs from code bank BANK_MORE (24): bank 4, the turtle's,
   is full; to regroup with the turtle in phase C. graphics.c reaches it
   through angle_big (core/far.c). */
#if defined(HAL_X16)
#pragma clang section text = ".bank24.text" rodata = ".bank24.rodata"
#endif

#include <string.h>

#include "core/bank.h"
#include "core/divide.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "prims/prims.h"
#include "services/turtle.h"

/* An angle input past +-TURTLE_LIMIT degrees (graphics.c takes the rest,
   as for distances): any number of degrees, as UCBLogo takes (RT 10000
   is RT 280), into *r as a fix16 within +-360. False if a is within the
   limit or isn't a number: graphics.c converts it, or reports it.

   A float is reduced by integer work on its bits, which is exact (float
   arithmetic would round a big angle's whole turns): f is m * 2^k with
   m a 24-bit whole number. For k >= 0 that is m mod 360 doubled k times
   mod 360; for k < 0 (only -12 to -1 here: |f| >= 2^12) it is the whole
   part's remainder plus the fraction's bits. Infinity or NaN is an
   error. */
BANKED_ENTRY bool angle_big_impl(obj a, fix16 *r)
{
    num n;
    if (!num_of(a, &n))
        return false;
    if (!n.isf) {
        if (n.i <= TURTLE_LIMIT && n.i >= -TURTLE_LIMIT)
            return false;
        *r = (fix16)smod32(n.i, 360) * 65536;
        return true;
    }
    uint32_t b;
    memcpy(&b, &n.f, 4);
    uint8_t e = (uint8_t)(b >> 23);   /* |f| < 2^12 below 139 */
    if (e < 139)
        return false;
    if (e == 0xFF)
        err_bad_input(a);
    uint32_t m = (b & 0x7FFFFFUL) | 0x800000UL;
    uint32_t v;   /* |f| mod 360, as a fix16 */
    if (e >= 150) {
        uint16_t q = (uint16_t)umod32(m, 360);
        for (uint8_t k = (uint8_t)(e - 150); k; --k) {
            q <<= 1;
            if (q >= 360)
                q -= 360;
        }
        v = (uint32_t)q << 16;
    } else {
        uint8_t sh = (uint8_t)(150 - e);
        v = (umod32(m >> sh, 360) << 16) | ((m << (16 - sh)) & 0xFFFF);
    }
    *r = (b >> 31) ? -(fix16)v : (fix16)v;
    return true;
}
