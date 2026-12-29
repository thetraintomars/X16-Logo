/* gfx_place.h — where gfx's code goes, from the program's gfx_config.h.
   Part of x16-kit (MIT licence; see README.md).

   The module is in five parts, each of which may be put in a bank of
   banked RAM (x16-kit/banks) by defining its bank number:

     GFX_LORES_BANK   320x240 plot and line     (gfx_lores.c)
     GFX_XOR_BANK     320x240 XOR lines          (gfx_xor.c)
     GFX_FILL_BANK    read, span, scan, ...      (gfx_fill.c, with GFX_FILL)
     GFX_HIRES_BANK   all of 640x480, and mode set-up (gfx_hires.c)

   A part whose bank isn't defined is resident. gfx.c is always resident:
   its gfx_plot, gfx_line, gfx_clear, gfx_set_mode, ... map the right bank
   and put the caller's back, so they may be called from anywhere. The
   fill helpers run in GFX_FILL_BANK and are called from code there (a
   flood fill), or are resident if it isn't defined.

   Other settings:
     GFX_FILL           build the fill helpers (gfx_fill.c)
     GFX_FLOOD_PIXELS, GFX_FLOOD_RUNS  the flood fill's arrays (gfx_flood.c,
                        256 each), unless the program gives its own store:
                        GFX_FLOOD_MARK (a statement marking the store's
                        top), GFX_FLOOD_PUSH(x, y), GFX_FLOOD_MORE (pixels
                        since the mark?), GFX_FLOOD_POP(x, y) (assigns),
                        and for a dithered 640x480 pen GFX_FLOOD_RUNS_BEGIN(),
                        GFX_FLOOD_SPAN(l, r, y), GFX_FLOOD_RUNS_PAINT(pen),
                        GFX_FLOOD_RUNS_END() (X16 Logo: its evaluator
                        stack and heap, src/gfx_config.h)
     GFX_TEXT_BANK, GFX_POLY_BANK  gfx_text.c's and gfx_poly.c's banks
                        (default GFX_FILL_BANK: they paint with its helpers,
                        so they must be resident or in that bank)
     GFX_POLY_POINTS    gfx_poly's arrays (128 points), unless the program
                        keeps them: GFX_POLY_X(i), GFX_POLY_Y(i), and the
                        sorted edges' store GFX_POLY_EDGES_MARK,
                        GFX_POLY_EDGE_ADD(e), GFX_POLY_EDGE(k),
                        GFX_POLY_EDGE_SET(k, e), GFX_POLY_EDGES_DROP();
                        GFX_POLY_ACTIVE, GFX_POLY_CROSS (128 words each);
                        GFX_SDIV32(a, b)
     GFX_NO_HIRES       320x240 only: no gfx_hires.c
     GFX_ON_MODE(m)     a statement run after each mode change, in
                        GFX_HIRES_BANK (Logo moves its console there)
     GFX_MODE_ALLOWED(m)  false: gfx_set_mode only clears the screen
                        (Logo, when its 640x480 module is left out) */
#ifndef GFX_PLACE_H
#define GFX_PLACE_H

#include <stdint.h>

#if defined(__has_include)
#if __has_include("gfx_config.h")
#include "gfx_config.h"
#endif
#endif

#define GFX_STR_(x) #x
#define GFX_STR(x) GFX_STR_(x)
/* #pragma clang section for bank b: a file's code and constants go there */
#define GFX_PRAGMA_(b)                                                        \
    _Pragma(GFX_STR(clang section text = GFX_STR(.bank##b.text) rodata = GFX_STR(.bank##b.rodata)))
#define GFX_PLACE(b) GFX_PRAGMA_(b)

/* an entry point into a part in a bank: never inlined into a caller
   elsewhere (link-time optimisation would copy it out of its bank) */
#define GFX_ENTRY __attribute__((noinline))

/* mapping a part's bank around a call, from resident code (banked code
   may not change the bank itself: x16-kit/banks's rule) */
#if defined(__mos__)
#define GFX_RAM_BANK (*(volatile uint8_t *)0x00)
#define GFX_IN_(b) uint8_t gfx_saved_ = GFX_RAM_BANK; GFX_RAM_BANK = (b)
#define GFX_OUT_ GFX_RAM_BANK = gfx_saved_
#endif

#if defined(__mos__) && defined(GFX_LORES_BANK)
#define GFX_IN_LORES GFX_IN_(GFX_LORES_BANK)
#define GFX_OUT_LORES GFX_OUT_
#else
#define GFX_IN_LORES
#define GFX_OUT_LORES
#endif
#if defined(__mos__) && defined(GFX_XOR_BANK)
#define GFX_IN_XOR GFX_IN_(GFX_XOR_BANK)
#define GFX_OUT_XOR GFX_OUT_
#else
#define GFX_IN_XOR
#define GFX_OUT_XOR
#endif
#if defined(__mos__) && defined(GFX_HIRES_BANK)
#define GFX_IN_HIRES GFX_IN_(GFX_HIRES_BANK)
#define GFX_OUT_HIRES GFX_OUT_
#else
#define GFX_IN_HIRES
#define GFX_OUT_HIRES
#endif

/* GFX_ZP: placed before gfx_m and gfx_xor (the mode and the XOR flag,
   read by every plot), e.g. a zero page section, so they stay there
   whatever else a program puts in zero page; nothing if not given */
#if !defined(GFX_ZP)
#define GFX_ZP
#endif
#if !defined(GFX_ON_MODE)
#define GFX_ON_MODE(m) ((void)0)
#endif
#if !defined(GFX_MODE_ALLOWED)
#define GFX_MODE_ALLOWED(m) 1
#endif

#endif
