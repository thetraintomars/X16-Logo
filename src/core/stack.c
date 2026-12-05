/* stack.c — evaluator stack (see stack.h). The functions here restore the
   RAM bank they found and stay out of line (see core/bank.h). */
#include "core/stack.h"
#include "core/error.h"
#include "core/heap.h"

#define BANKSAFE __attribute__((noinline))

uint16_t sp;
uint16_t sbase;
uint8_t  stack_bank0;
uint8_t  swin_lo[256], swin_hi[256];

void stack_init(uint8_t first_bank)
{
    stack_bank0 = first_bank;
    stack_reset();
}

void stack_reset(void) { sp = sbase = 0; }

void stack_overflow(void) { err_simple("Stack overflow"); }

#if defined(HAL_HOST)
#include <stdio.h>
#include <stdlib.h>
void stack_bad_index(uint16_t i)
{
    fprintf(stderr, "internal error: stack entry %u read or written above top %u\n",
            (unsigned)i, (unsigned)sp);
    abort();
}
#endif

#if !defined(HAL_X16)   /* on the X16 these are in core/raw_x16.s */
/* Window full (sp - sbase == STACK_WIN): write its oldest STACK_SPILL
   entries to banked RAM. Leaves a stack bank mapped (callers are the
   evaluator, or the bank-safe wrappers below). */
__attribute__((noinline)) void stack_spill(void)
{
    for (uint8_t d = 0; d < STACK_SPILL; ++d) {
        uint16_t i = (uint16_t)(sbase + d);
        sraw_set(i, (obj)(swin_lo[(uint8_t)i] | (swin_hi[(uint8_t)i] << 8)));
    }
    sbase += STACK_SPILL;
}

/* Window empty (sp == sbase > 0): read the STACK_SPILL entries below it
   (or all of them, if fewer) back into the window. */
__attribute__((noinline)) void stack_refill(void)
{
    uint8_t k = sbase < STACK_SPILL ? (uint8_t)sbase : STACK_SPILL;
    sbase -= k;
    for (uint8_t d = 0; d < k; ++d) {
        uint16_t i = (uint16_t)(sbase + d);
        obj v = sraw_get(i);
        swin_lo[(uint8_t)i] = (uint8_t)v;
        swin_hi[(uint8_t)i] = (uint8_t)(v >> 8);
    }
}
#endif

BANKSAFE obj sget(uint16_t i)
{
    PROF(stack);
    uint8_t saved = mem_bank_get();
    obj v = sw_get(i);
    mem_bank_set(saved);
    return v;
}

BANKSAFE void sset(uint16_t i, obj v)
{
    PROF(stack);
    uint8_t saved = mem_bank_get();
    sw_set(i, v);
    mem_bank_set(saved);
}

BANKSAFE void spush(obj v)
{
    uint8_t saved = mem_bank_get();
    sw_push(v);
    mem_bank_set(saved);
}

BANKSAFE obj spop(void)
{
    uint8_t saved = mem_bank_get();
    obj v = sw_pop();
    mem_bank_set(saved);
    return v;
}
