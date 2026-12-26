/*
 * heapraw.h — fast node access for RESIDENT code only.
 *
 * Node storage is "planar": each 8 KB heap bank holds 1024 nodes as eight
 * 1 KB planes, one per byte of the node:
 *
 *   $A000 tag   $A400 extra   $A800 a.lo   $AC00 a.hi
 *   $B000 b.lo  $B400 b.hi    $B800 c.lo   $BC00 c.hi
 *
 * so a field's address is  plane + (handle & $3FF)  and the bank is
 * heap_banks[handle >> 10]: no multiplication or long shifts, which
 * matters on a 6502. The table (heap.c) lets the heap use any free RAM
 * banks, such as a module's that was left out (phase C, 2026-12-26):
 * one cycle more than adding a first bank.
 *
 * These helpers map the heap bank and do NOT restore the previous one.
 * Only resident code that restores the bank itself before returning to a
 * banked caller may use them (heap.c, eval.c). Everything else uses the
 * node_* functions in heap.h.
 */
#ifndef HEAPRAW_H
#define HEAPRAW_H

#include "core/obj.h"
#include "hal/hal.h"

extern uint8_t heap_banks[32];   /* heap bank k's RAM bank */

enum { P_TAG, P_EXTRA, P_ALO, P_AHI, P_BLO, P_BHI, P_CLO, P_CHI };

/* map h's bank; return a pointer to its byte in plane 0 */
static inline volatile uint8_t *hraw_map(obj h)
{
    mem_bank_set(heap_banks[(uint8_t)(h >> 10)]);
    return MEM_WINDOW + (h & 0x3FF);
}

#define HPL(p, plane) ((p)[(uint16_t)(plane) << 10])

static inline obj hraw_16(volatile uint8_t *p, uint8_t lo)
{
    return (obj)(HPL(p, lo) | (HPL(p, lo + 1) << 8));
}

static inline void hraw_set16(volatile uint8_t *p, uint8_t lo, obj v)
{
    HPL(p, lo) = (uint8_t)v;
    HPL(p, lo + 1) = (uint8_t)(v >> 8);
}

#if defined(HAL_X16)
/* hand-written in core/raw_x16.s */
uint8_t hraw_tag(obj h);
uint8_t hraw_extra(obj h);
obj     hraw_a(obj h);
obj     hraw_b(obj h);
obj     hraw_c(obj h);
void    hraw_set_a(obj h, obj v);
#else
static inline uint8_t hraw_tag(obj h) { return HPL(hraw_map(h), P_TAG) & 0x7F; }
static inline uint8_t hraw_extra(obj h) { return HPL(hraw_map(h), P_EXTRA); }
static inline obj hraw_a(obj h) { return hraw_16(hraw_map(h), P_ALO); }
static inline obj hraw_b(obj h) { return hraw_16(hraw_map(h), P_BLO); }
static inline obj hraw_c(obj h) { return hraw_16(hraw_map(h), P_CLO); }
static inline void hraw_set_a(obj h, obj v) { hraw_set16(hraw_map(h), P_ALO, v); }
#endif

#endif
