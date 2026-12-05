/*
 * stack.h — the evaluator's stack.
 *
 * One logical stack of up to STACK_MAX 16-bit entries, indexed 0..sp-1.
 * The top part, entries sbase..sp-1, lives in a window in low RAM: a
 * 256-slot ring (swin_lo / swin_hi) where entry i is in slot i & 255,
 * holding at most STACK_WIN entries. Everything below sbase lives in
 * banked RAM. When the window fills, its oldest STACK_SPILL entries are
 * written out to banked RAM; when a pop empties it, up to STACK_SPILL are
 * read back. Most evaluator traffic is near the top, so it rarely leaves
 * low RAM.
 *
 * Banked part: 4096 entries per 8 KB bank, as two planes: low bytes at
 * $A000 + (i & $FFF), high bytes at $B000 + (i & $FFF).
 *
 * spush / spop / sget / sset restore the RAM bank they found (safe to
 * call from anywhere). The sw_* versions may leave a stack bank mapped and
 * are for the evaluator only (eval.c restores the bank on exit).
 *
 * Indices >= sp are dead: sw_setsp() may discard them, so never read an
 * entry above the new top after lowering sp (the host build checks).
 */
#ifndef STACK_H
#define STACK_H

#include "core/obj.h"
#include "hal/hal.h"

#define STACK_MAX 16384u   /* entries; indices fit in a fixnum */

/* most entries kept in low RAM (< 256, the ring size); tests build the
   host with a tiny window to exercise spilling */
#ifndef STACK_WIN
#define STACK_WIN 240
#endif
#if STACK_WIN < 2 || STACK_WIN > 255 || STACK_WIN % 2
#error "STACK_WIN must be even and between 2 and 254"
#endif
#define STACK_SPILL (STACK_WIN / 2)   /* entries moved per spill / refill */
#if defined(HAL_X16) && STACK_WIN != 240
#error "core/raw_x16.s assumes STACK_WIN == 240"
#endif

/* number of entries in use; linker name stack_sp, since "sp" is a
   register name to the assembler (core/raw_x16.s uses it) */
extern uint16_t sp __asm__("stack_sp");
extern uint16_t sbase;        /* first entry held in the window */
extern uint8_t  stack_bank0;
extern uint8_t  swin_lo[256], swin_hi[256];   /* ring: entry i in slot i & 255 */

void stack_init(uint8_t first_bank);
void stack_reset(void);       /* empty the stack */
void spush(obj v);
obj  spop(void);
obj  sget(uint16_t i);
void sset(uint16_t i, obj v);
__attribute__((noreturn)) void stack_overflow(void);
void stack_spill(void);       /* window full: write the oldest out */
void stack_refill(void);      /* window empty, sbase > 0: read some back */
#if defined(HAL_HOST)
__attribute__((noreturn)) void stack_bad_index(uint16_t i);
#define STACK_CHECK(i) do { if ((i) >= sp) stack_bad_index(i); } while (0)
#else
#define STACK_CHECK(i) ((void)0)
#endif

/* ---- banked part: raw access, leaves the stack bank mapped ----------- */

#if defined(HAL_X16)
/* hand-written in core/raw_x16.s */
obj  sraw_get(uint16_t i);
void sraw_set(uint16_t i, obj v);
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
#endif

/* ---- whole stack, for the evaluator ---------------------------------- */

#if defined(HAL_X16)
/* hand-written in core/raw_x16.s; same behaviour as the C below */
obj  sw_get(uint16_t i);
void sw_set(uint16_t i, obj v);
void sw_push(obj v);
obj  sw_pop(void);
#else
static inline obj sw_get(uint16_t i)
{
    STACK_CHECK(i);
    if (i >= sbase)
        return (obj)(swin_lo[(uint8_t)i] | (swin_hi[(uint8_t)i] << 8));
    return sraw_get(i);
}

static inline void sw_set(uint16_t i, obj v)
{
    STACK_CHECK(i);
    if (i >= sbase) {
        swin_lo[(uint8_t)i] = (uint8_t)v;
        swin_hi[(uint8_t)i] = (uint8_t)(v >> 8);
    } else {
        sraw_set(i, v);
    }
}

static inline void sw_push(obj v)
{
    if (sp >= STACK_MAX)
        stack_overflow();
    if ((uint16_t)(sp - sbase) == STACK_WIN)
        stack_spill();
    swin_lo[(uint8_t)sp] = (uint8_t)v;
    swin_hi[(uint8_t)sp] = (uint8_t)(v >> 8);
    ++sp;
}

static inline obj sw_pop(void)
{
    if (sp == sbase)
        stack_refill();
    --sp;
    return (obj)(swin_lo[(uint8_t)sp] | (swin_hi[(uint8_t)sp] << 8));
}
#endif

/* lower the top to n (<= sp); entries n.. are discarded */
static inline void sw_setsp(uint16_t n)
{
    sp = n;
    if (n < sbase)
        sbase = n;   /* window now empty; [0, n) is all in banked RAM */
}

#endif
