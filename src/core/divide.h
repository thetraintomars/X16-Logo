/* divide.h — integer division without a second copy of the routines.
 *
 * On the X16, `/` and `%` on 32-bit values call llvm-mos's __udivsi3,
 * __umodsi3, __divsi3 or __modsi3, and on 16-bit ones __udivhi3, each a
 * separate copy of the long division in resident RAM (about 1.2 KB
 * together), beside __udivmodsi4 and __udivmodhi4, which give quotient
 * and remainder at once (a / b and a % b of the same values: fmt_u32).
 * These helpers use only the last two (divide.c, resident). Use them
 * instead of `/` and `%` on variables: a divide by a power of two (a
 * shift) needs none. On the host they are the plain operators.
 *
 * As in C: quotients truncate toward zero and a remainder has the
 * dividend's sign. b must not be 0, nor sdiv32(INT32_MIN, -1); but
 * smod32(a, -1) is 0 for every a (C's INT32_MIN % -1 overflows).
 */
#ifndef DIVIDE_H
#define DIVIDE_H

#include <stdint.h>

#if defined(HAL_X16)
uint32_t udiv32(uint32_t a, uint32_t b);
uint32_t umod32(uint32_t a, uint32_t b);
int32_t  sdiv32(int32_t a, int32_t b);
int32_t  smod32(int32_t a, int32_t b);
uint16_t udiv16(uint16_t a, uint16_t b);
#else
static inline uint32_t udiv32(uint32_t a, uint32_t b) { return a / b; }
static inline uint32_t umod32(uint32_t a, uint32_t b) { return a % b; }
static inline int32_t sdiv32(int32_t a, int32_t b) { return a / b; }
static inline int32_t smod32(int32_t a, int32_t b) { return b == -1 ? 0 : a % b; }
static inline uint16_t udiv16(uint16_t a, uint16_t b) { return (uint16_t)(a / b); }
#endif

#endif
