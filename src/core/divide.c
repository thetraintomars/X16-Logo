/* divide.c — the X16's integer division helpers (divide.h). Resident:
   called from every bank. noinline: one copy each, or LTO copies them
   (and their sign handling) into every caller's bank. */
#include "core/divide.h"

#if defined(HAL_X16)
/* llvm-mos's runtime library (mos-platform/common/crt/divmod.cc) */
uint32_t __udivmodsi4(uint32_t a, uint32_t b, uint32_t *rem);
uint16_t __udivmodhi4(uint16_t a, uint16_t b, uint16_t *rem);

__attribute__((noinline)) uint32_t udiv32(uint32_t a, uint32_t b)
{
    uint32_t r;
    return __udivmodsi4(a, b, &r);
}

__attribute__((noinline)) uint32_t umod32(uint32_t a, uint32_t b)
{
    uint32_t r;
    __udivmodsi4(a, b, &r);
    return r;
}

static uint32_t magnitude(int32_t v) { return v < 0 ? (uint32_t)0 - (uint32_t)v : (uint32_t)v; }

__attribute__((noinline)) int32_t sdiv32(int32_t a, int32_t b)
{
    uint32_t q = udiv32(magnitude(a), magnitude(b));
    return (a < 0) != (b < 0) ? (int32_t)((uint32_t)0 - q) : (int32_t)q;
}

__attribute__((noinline)) int32_t smod32(int32_t a, int32_t b)
{
    uint32_t r = umod32(magnitude(a), magnitude(b));
    return a < 0 ? (int32_t)((uint32_t)0 - r) : (int32_t)r;
}

__attribute__((noinline)) uint16_t udiv16(uint16_t a, uint16_t b)
{
    uint16_t r;
    return __udivmodhi4(a, b, &r);
}
#endif
