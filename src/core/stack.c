/* stack.c — evaluator stack (see stack.h). The functions here restore the
   RAM bank they found and stay out of line (see core/bank.h). */
#include "core/stack.h"
#include "core/error.h"
#include "core/heap.h"

#define BANKSAFE __attribute__((noinline))

ZEROPAGE uint16_t sp;          /* used by core/raw_x16.s */
ZEROPAGE uint8_t stack_bank0;
#if defined(HAL_X16)
/* core/raw_x16.s SMAP's cache: the stack bank and page of the entries
   whose index has high byte smap_hi ($FF: none yet) */
ZEROPAGE uint8_t smap_hi, smap_bank, smap_page;
#endif

void stack_init(uint8_t first_bank)
{
    stack_bank0 = first_bank;
#if defined(HAL_X16)
    smap_hi = 0xFF;   /* indexes stop below $7F00 */
#endif
    sp = 0;
}

void stack_overflow(void) { err_simple(2, "Stack overflow"); }

#if !defined(HAL_X16)   /* the X16's are in core/raw_x16.s */
obj pushbuf[PUSHBUF_N];

void stack_pushv(uint8_t n)
{
    for (uint8_t i = 0; i < n; ++i)
        sraw_push(pushbuf[i]);
}

obj stack_field(uint8_t i) { return sget((uint16_t)(sp - 1 - i)); }
#endif

BANKSAFE obj sget(uint16_t i)
{
    PROF(stack);
    uint8_t saved = mem_bank_get();
    obj v = sraw_get(i);
    mem_bank_set(saved);
    return v;
}

BANKSAFE void sset(uint16_t i, obj v)
{
    PROF(stack);
    uint8_t saved = mem_bank_get();
    sraw_set(i, v);
    mem_bank_set(saved);
}

void spush(obj v)
{
    if (sp >= STACK_MAX)
        stack_overflow();
    sset(sp++, v);
}

obj spop(void) { return sget(--sp); }
