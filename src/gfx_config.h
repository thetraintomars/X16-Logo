/* gfx_config.h — X16 Logo's settings for x16-kit/gfx (its gfx_place.h
   says what each means). The banks are core/bank.h's: the lo-res line
   with the turtle's helpers (15), the XOR line where there was room (20),
   FILL's (13), and the 640x480 module (25, BANK_HIRES), which phase C can
   leave out (core/module.h). SELFTEST.PRG has no code banks: lo-res
   only, and no FILL. */
#ifndef LOGO_GFX_CONFIG_H
#define LOGO_GFX_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

#if defined(LOGO_SELFTEST)
#define GFX_NO_HIRES 1
#else
#define GFX_FILL 1
#if defined(HAL_X16)
#define GFX_ZP __attribute__((section(".zp.bss")))   /* gfx_m, gfx_xor (hal.h ZEROPAGE) */
#define GFX_LORES_BANK 15
#define GFX_XOR_BANK 20
#define GFX_FILL_BANK 13
#define GFX_HIRES_BANK 25
#endif
/* after a mode change: the console, MORE's page size and the mouse's
   range follow (x16/console.c, in bank 25; host: hal_host.c) */
void logo_gfx_mode(uint8_t m);
#define GFX_ON_MODE(m) logo_gfx_mode(m)
/* with the 640x480 module left out the screen is always 320x240:
   SETRES 640 gives its error, LORES only clears the drawing */
bool logo_gfx_allowed(uint8_t m);
#define GFX_MODE_ALLOWED(m) logo_gfx_allowed(m)
/* the flood fill's store (gfx_flood.c): the pixels waiting on the
   evaluator stack, two fixnums each (it has room for 32,000), and a
   dithered pen's runs on a list on the heap (prims/fill.c fill_runs, a
   GC root while it is made), as FILL always kept them */
#include "core/heap.h"
#include "core/stack.h"
extern obj fill_runs;
#define GFX_FLOOD_MARK uint16_t fl_base = sp
#define GFX_FLOOD_PUSH(x, y) (spush(mkfix(x)), spush(mkfix(y)))
#define GFX_FLOOD_MORE (sp > fl_base)
#define GFX_FLOOD_POP(x, y) ((y) = (int16_t)fixval(spop()), (x) = (int16_t)fixval(spop()))
#define GFX_FLOOD_RUNS_BEGIN() (fill_runs = NIL, PROTECT(fill_runs))
#define GFX_FLOOD_SPAN(l, r, y)                                                                    \
    do { /* one allocation a statement (GC: fill_runs is protected) */                            \
        fill_runs = cons(mkfix(r), fill_runs);                                                    \
        fill_runs = cons(mkfix(l), fill_runs);                                                    \
        fill_runs = cons(mkfix(y), fill_runs);                                                    \
    } while (0)
#define GFX_FLOOD_RUNS_PAINT(pen)                                                                  \
    do {                                                                                           \
        for (obj s_ = fill_runs; s_ != NIL; s_ = cdr(cdr(cdr(s_))))                                 \
            gfx_span((int16_t)fixval(car(cdr(s_))), (int16_t)fixval(car(cdr(cdr(s_)))),             \
                     (int16_t)fixval(car(s_)), (pen));                                             \
    } while (0)
#define GFX_FLOOD_RUNS_END() (UNPROTECT(1), fill_runs = NIL)
/* FILLED's polygon (gfx_poly.c, .POLYEND in prims/fill.c): its points
   on the evaluator stack from poly_base (x, y fixnums), the sorted edges
   pushed after them, the crossings in the text buffers (free while
   FILLED fills), Logo's division */
#include "core/divide.h"
extern uint16_t poly_base;   /* prims/fill.c */
#if defined(HAL_X16)   /* prims/prims.h's text buffers: golden RAM */
#include "core/memmap.h"
#define LOGO_TXT_A ((char *)TXT_A)
#define LOGO_TXT_B ((char *)TXT_B)
#else
extern char txt_a[256], txt_b[256];
#define LOGO_TXT_A txt_a
#define LOGO_TXT_B txt_b
#endif
#define GFX_POLY_X(i) ((int16_t)fixval(sget(poly_base + 2 * (i))))
#define GFX_POLY_Y(i) ((int16_t)fixval(sget(poly_base + 2 * (i) + 1)))
#define GFX_POLY_EDGES_MARK uint16_t ebase = sp
#define GFX_POLY_EDGE_ADD(e) spush(mkfix(e))
#define GFX_POLY_EDGE(k) ((uint16_t)fixval(sget(ebase + (k))))
#define GFX_POLY_EDGE_SET(k, e) sset(ebase + (k), mkfix(e))
#define GFX_POLY_EDGES_DROP() ((void)0)   /* (.POLYEND puts sp back) */
#define GFX_POLY_ACTIVE LOGO_TXT_A
#define GFX_POLY_CROSS LOGO_TXT_B
#define GFX_SDIV32(a, b) sdiv32((a), (b))
#endif

#endif
