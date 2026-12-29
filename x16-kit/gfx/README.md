# gfx — bitmap graphics for the Commander X16

**Status (2026-12-28): done; X16 Logo builds from it** (its settings:
`../../src/gfx_config.h`), with every test passing as before, the same
bank sizes and the same speed. It was X16 Logo's `src/hal/x16/gfx.c`, `src/hal/hires.c`,
`src/hal/x16/screen.c` and the lo-res half of `src/hal/host/hal_host.c`,
so that X16 Logo and X16 Forth draw with the same code, and anyone else
can too. It is the first of
three planned modules (docs/MODULES.md items 5, 7 and 9): graphics, then
sound, then the turtle.

## What it does

Two bitmap modes on VERA's layer 0:

| Mode | Size | Colours | Notes |
|---|---|---|---|
| `GFX_LORES` | 320×240 | 256, one byte a pixel | a colour is a palette entry |
| `GFX_HIRES` | 640×480 | 4, two bits a pixel | the four are palette entries 240-243; any other colour is drawn as a 4×4 ordered dither of the two nearest, or the nearest one with dithering off |

Both use the same 76,800 bytes of VRAM. Every routine clips to the
screen. Lines are Bresenham's walk, the same on every platform, so a
picture's checksum is the same on the X16 and on a PC.

## The API (gfx.h)

The same names X16 Logo uses now, so Logo's callers don't change:

```c
enum { GFX_LORES, GFX_HIRES };
extern uint8_t gfx_m;                    /* the mode */
uint16_t gfx_width(void), gfx_height(void);
void gfx_set_mode(uint8_t m);            /* sets VERA up, clears to colour 0 */
void gfx_clear(uint8_t color);
void gfx_plot(int16_t x, int16_t y, uint8_t color);
void gfx_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color);
extern uint8_t gfx_xor;                  /* GFX_XOR, GFX_XOR_TAIL: XOR drawing */
uint8_t gfx_read(int16_t x, int16_t y);  /* 0 off the screen */
void gfx_span(int16_t x0, int16_t x1, int16_t y, uint8_t color);
uint16_t gfx_scan(int16_t x, int16_t end, int16_t y, uint8_t color, bool want);
bool gfx_leaves(uint8_t color, uint8_t old), gfx_solid(uint8_t color);
void gfx_hires_colors(const uint8_t c[4]);
void gfx_dither(bool on);
uint32_t gfx_checksum(void);             /* of every pixel; 0 for a blank screen */
```

`gfx_span`, `gfx_scan`, `gfx_leaves` and `gfx_solid` are what a flood
fill needs; `gfx_flood(x, y, pen)` is the flood fill itself (Logo's FILL
and FILLAT, 2026-12-29: `gfx_flood.c`), a row at a time, from a pixel
over every pixel of its colour joined to it. In 640x480 a dithered pen
whose pattern holds the colour being filled over floods in a solid
colour first and paints the pattern over just those runs. Its pixels
waiting and those runs are the program's own store (`GFX_FLOOD_PUSH`
... in `gfx_config.h`: X16 Logo's evaluator stack and heap) or arrays
of `GFX_FLOOD_PIXELS` and `GFX_FLOOD_RUNS` (256 each; a fill that would
need more leaves the rest unpainted). A program that doesn't fill
leaves all of them out (no `GFX_FILL`).

With them too (2026-12-29, from Logo's LABEL and FILLED):
`gfx_text(x, y, s, n, pen)` draws n characters in the X16's own 8x8
ISO-8859-15 font (`font_iso.inc`, from the X16 ROM: public domain;
X16 Logo's `tools/make_label_font.py` makes it), the first one's bottom
left pixel at (x, y); `gfx_poly(n, pen)` fills a polygon of n points,
even-odd, by rows (an edge counts from its top row to just above its
bottom one, so a corner counts once; an outline drawn after covers the
rows that leaves). Its points are `gfx_poly_x`, `gfx_poly_y`
(`GFX_POLY_POINTS`, 128) unless the program keeps them (X16 Logo: its
evaluator stack, `GFX_POLY_X` ... in its `gfx_config.h`). An edge's
crossings are worked out from its first point, so the same points in
the other order can differ by a pixel here and there. `GFX_TEXT_BANK`,
`GFX_POLY_BANK` (default `GFX_FILL_BANK`) place them; they paint with
the fill helpers, so they must be in that bank or resident. And
`gfx_rect(x0, y0, x1, y1, color)`, a filled rectangle (corners
inclusive, either way round, clipped), a span a row, in gfx_fill.c.
None of the span-drawn shapes XOR; `gfx_plot` and `gfx_line` do while
`gfx_xor` is set.

## Files

| File | What |
|---|---|
| `gfx.h` | the API above |
| `gfx_io.h` | the five routines all drawing goes through: `vr_seek(a, step)`, `vr_get()`, `vr_put(v)` (video memory as a byte stream, with VERA's auto-step), `pal_get(i)`, `pal_set(i, rgb)`. X16: inline, straight to VERA's data port (no cost over writing VERA directly). Elsewhere: `gfx_host.c`'s arrays. |
| `gfx.c` | mode dispatch, clear, checksum; the resident entry points |
| `gfx_lores.c` | 320×240 drawing, through `gfx_io.h` |
| `gfx_hires.c` | 640×480 drawing and dithering, through `gfx_io.h` (Logo's hires.c as it is) |
| `gfx_flood.c` | the flood fill (with `GFX_FILL`), from Logo's prims/fill.c |
| `gfx_text.c`, `font_iso.inc` | text in the X16's font (with `GFX_FILL`), from Logo's LABEL |
| `gfx_poly.c` | a polygon filled (with `GFX_FILL`), from Logo's FILLED |
| `gfx_x16.c` | VERA's display set-up for each mode (Logo's x16/screen.c) |
| `gfx_place.h` | where each part goes, from the program's `gfx_config.h` |
| `gfx_host.c` | VRAM as an array, for testing on a PC (the program supplies `gfx_host_pal[256]`, its starting palette) |
| `example/draw.c`, `example/pictures.h` | an X16 program that draws eight pictures in both modes (two flood fills: a box with a wall, and a dithered fill over a colour its pattern has; two of rectangles, text and an even-odd star, in each mode) and prints their checksums |
| `test/test_gfx.c` | the same pictures on a PC, whose checksums must be the X16's, and checks of XOR, read, scan and clipping |
| `test.sh` | builds and runs both (`make kit-test` in X16 Logo runs it) |

Today Logo has two lo-res implementations, VERA's in gfx.c and a host
copy in hal_host.c that must stay in step. With `gfx_io.h`, there is one.

## Where the code goes: `gfx_config.h`

A program that keeps code in banked RAM (with x16-kit/banks) says where
each part goes in its own `gfx_config.h`; without one, everything is
resident.

```c
/* X16 Logo's, as now */
#define GFX_LORES_BANK 15   /* plot, line */
#define GFX_XOR_BANK   20   /* XOR lines in lo-res */
#define GFX_FILL_BANK  13   /* read, span, scan, leaves, solid */
#define GFX_HIRES_BANK 25   /* all of 640x480, and the mode set-up */
#define GFX_FILL 1          /* build the fill helpers */
#define GFX_ON_MODE(m) logo_gfx_mode(m)  /* after a mode change */
```

`gfx_plot`, `gfx_line`, `gfx_clear` and `gfx_set_mode` stay resident
and map the right bank, so anyone may call them. The fill helpers run
in `GFX_FILL_BANK` and are called from there, as Logo's FILL is.
`GFX_ON_MODE` is the program's own hook: Logo moves its console, MORE's
page size and the mouse's range there, and its module guard (when the
640×480 module is left out) stays in Logo, outside the kit.

## Using it

1. Put the KERNAL in screen mode $80 (`cx16_k_screen_mode_set(0x80)`)
   first: gfx's 320×240 is that mode's layer 0, kept as it is the first
   time `gfx_set_mode` is called and put back after 640×480.
2. Compile `gfx.c gfx_lores.c gfx_xor.c gfx_hires.c` (and `gfx_fill.c`
   with `-DGFX_FILL`) with `-I` this folder. For a program all in
   resident RAM that is all; `example/draw.c` is one.
3. To put parts in banks (x16-kit/banks), write a `gfx_config.h`
   somewhere on the include path, as above.
4. `gfx_set_mode(GFX_LORES)`, then draw.

## Not in this module

- Sprites (Logo's turtles): with the turtle module.
- Text over the bitmap (Logo's console): docs/MODULES.md item 10.
- The mouse and joysticks: small, and with the event code later.

## How it is checked

- Logo builds from the kit with the config above, and must pass every
  test as before: the host suites, the golden checksums, the emulator
  suites at 2 MB and 512 KB, and the bank checker.
- The graphics benchmarks (squares, circles, fill) must not get slower
  (docs: the performance gate).
- The kit's own test draws four pictures in both modes on a PC and in
  x16emu, and requires the same checksums.
- Then X16 Forth builds it with its own config, for phase 3.
