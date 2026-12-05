/*
 * stack.h — the evaluator's stack, held in banked RAM.
 *
 * 4096 entries per 8 KB bank, stored as two planes: low bytes at
 * $A000 + (i & $FFF), high bytes at $B000 + (i & $FFF).
 *
 * spush / spop / sget / sset restore the RAM bank they found (safe to
 * call from anywhere). The sraw_* versions don't, and are for the
 * evaluator's inner loop only (eval.c restores the bank on exit).
 */
#ifndef STACK_H
#define STACK_H

#include "core/obj.h"
#include "hal/hal.h"

#define STACK_MAX 0x7F00u  /* entries; saved indices fit in a fixnum (see enc() in eval.c) */

/* number of entries in use; linker name stack_sp, since "sp" is a
   register name to the assembler (core/raw_x16.s uses it) */
extern uint16_t sp __asm__("stack_sp");
extern uint8_t  stack_bank0;

void stack_init(uint8_t first_bank);
void spush(obj v);
obj  spop(void);
obj  sget(uint16_t i);
void sset(uint16_t i, obj v);
__attribute__((noreturn)) void stack_overflow(void);

#if defined(HAL_X16)
/* hand-written in core/raw_x16.s */
obj  sraw_get(uint16_t i);
void sraw_set(uint16_t i, obj v);
void sraw_push(obj v);
obj  sraw_pop(void);
#else
static inline volatile uint8_t *sraw_map(uint16_t i)
{
    mem_bank_set((uint8_t)(stack_bank0 + (uint8_t)(i >> 12)));
    return MEM_WINDOW + (i & 0x0FFF);
}

static inline obj sraw_get(uint16_t i)
{
    volatile uint8_t *p = sraw_map(i);
    return (obj)(p[0] | (p[0x1000] << 8));
}

static inline void sraw_set(uint16_t i, obj v)
{
    volatile uint8_t *p = sraw_map(i);
    p[0] = (uint8_t)v;
    p[0x1000] = (uint8_t)(v >> 8);
}

static inline void sraw_push(obj v)
{
    if (sp >= STACK_MAX)
        stack_overflow();
    sraw_set(sp++, v);
}

static inline obj sraw_pop(void) { return sraw_get(--sp); }
#endif

#endif
