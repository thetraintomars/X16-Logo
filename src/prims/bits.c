/*
 * bits.c — BITAND BITOR BITXOR BITNOT ASHIFT LSHIFT, and RERANDOM.
 * Code bank 14 (BANK_TURTLES: room; bank 2 with the other arithmetic had
 * none).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank14.text" rodata = ".bank14.rodata"
#endif

#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "prims/prims.h"

extern uint32_t rng_state;   /* RANDOM's generator (arith.c) */

/* ---- bits (UCBLogo: 32-bit integers; a number with a decimal point is
   refused even if whole, as there) ---------------------------------- */

static int32_t bit_arg(uint8_t i)
{
    num n;
    if (!num_of(pargs[i], &n) || n.isf)
        err_bad_input(pargs[i]);
    return n.i;
}

/* BITAND BITOR BITXOR: any number of inputs; none gives -1, 0, 0 */
static obj bit_ops(uint8_t op)
{
    int32_t r = op == 0 ? -1 : 0;
    for (uint8_t i = 0; i < pargc; ++i) {
        int32_t v = bit_arg(i);
        r = op == 0 ? r & v : op == 1 ? r | v : r ^ v;
    }
    return num_from_i32(r);
}

obj p_bitand(void) { return bit_ops(0); }
obj p_bitor(void) { return bit_ops(1); }
obj p_bitxor(void) { return bit_ops(2); }
obj p_bitnot(void) { return num_from_i32(~bit_arg(0)); }

/* ASHIFT n k / LSHIFT n k: shift left k bits (right if k is negative),
   ASHIFT keeping the sign, LSHIFT bringing in zeros */
static obj bit_shift(bool arith)
{
    int32_t v = bit_arg(0), k = bit_arg(1);
    uint32_t u = (uint32_t)v;
    if (k >= 32 || k <= -32)
        return num_from_i32(k > 0 || !arith || v >= 0 ? 0 : -1);
    if (k >= 0)
        return num_from_i32((int32_t)(u << k));
    k = -k;
    return num_from_i32(arith ? v >> k : (int32_t)(u >> k));
}

obj p_ashift(void) { return bit_shift(true); }
obj p_lshift(void) { return bit_shift(false); }

/* RERANDOM, (RERANDOM seed): RANDOM's sequence starts again, the same
   for the same seed (UCBLogo's purpose: a program that can be rerun) */
obj p_rerandom(void)
{
    uint32_t s = pargc ? (uint32_t)arg_int(0) : 0;
    s ^= 0x2545F491u;
    rng_state = s ? s : 0x2545F491u;   /* xorshift's state can't be 0 */
    return NOVALUE;
}
