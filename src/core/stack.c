/* stack.c — evaluator stack: 4096 16-bit entries per 8 KB bank. */
#include "core/stack.h"
#include "core/error.h"
#include "hal/hal.h"

uint16_t sp;
static uint8_t bank0;

static inline volatile uint8_t *slot(uint16_t i)
{
    mem_bank_set((uint8_t)(bank0 + (i >> 12)));
    return MEM_WINDOW + ((i & 0x0FFF) << 1);
}

void stack_init(uint8_t first_bank)
{
    bank0 = first_bank;
    sp = 0;
}

void spush(obj v)
{
    if (sp >= STACK_MAX)
        err_simple("Stack overflow");
    volatile uint8_t *p = slot(sp++);
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

obj spop(void)
{
    volatile uint8_t *p = slot(--sp);
    return (obj)(p[0] | (p[1] << 8));
}

obj sget(uint16_t i)
{
    volatile uint8_t *p = slot(i);
    return (obj)(p[0] | (p[1] << 8));
}

void sset(uint16_t i, obj v)
{
    volatile uint8_t *p = slot(i);
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}
