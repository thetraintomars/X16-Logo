/* lines.c — FILLED's outline (Logo's), in code bank BANK_LINES (17)
 * with x16-kit/turtle's lines past the screen's edges (its
 * turtle_lines.c: wrapped, clipped, and the moving turtles' trails;
 * src/turtle_config.h), through far.c. They were this file until
 * 2026-12-28.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank17.text" rodata = ".bank17.rodata"
#endif

#include "core/bank.h"
#include "core/heap.h"
#include "core/stack.h"
#include "hal/hal.h"
#include "services/turtle.h"

/* FILLED's outline: lines in the pen colour through the n points on the
   evaluator stack from base (x, y fixnums), back to the first, clipped
   (the points may be off the screen). */
BANKED_ENTRY void turtle_outline_impl(uint16_t base, uint16_t n)
{
    if (screen_get() == SCREEN_TEXT)   /* as turtle.c show_graphics */
        screen_set(SCREEN_SPLIT);
    uint8_t c = turtle_ink();   /* erasing: the background; never XORed */
    int16_t x0 = (int16_t)fixval(sget(base)), y0 = (int16_t)fixval(sget(base + 1));
    for (uint16_t i = 1; i <= n; ++i) {
        uint16_t k = i < n ? base + 2 * i : base;   /* then back to the start */
        int16_t x1 = (int16_t)fixval(sget(k)), y1 = (int16_t)fixval(sget(k + 1));
        turtle_edge_line(x0, y0, x1, y1, c, LINE_CLIPPED);   /* x16-kit/turtle, this bank */
        x0 = x1;
        y0 = y1;
    }
}

