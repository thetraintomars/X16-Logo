/* gfx.h — bitmap graphics for the Commander X16: 320x240 in 256
   colours, or 640x480 in 4, on VERA's layer 0. Part of x16-kit (MIT
   licence; see README.md). Where each part's code goes: gfx_place.h.

   Origin top-left; every routine clips to the screen.
     GFX_LORES  320x240, one byte a pixel; a colour is a palette entry.
     GFX_HIRES  640x480, 2 bits a pixel. The four colours are palette
                entries 240-243 (gfx_hires_colors copies chosen ones
                there), so pen colours 240-243 draw them solid and
                gfx_read gives 240-243. Any other colour is drawn as a
                4x4 ordered (Bayer) pattern of the two nearest of the
                four, mixed in the nearest proportion, or as the nearest
                one with dithering off (gfx_dither).
   Both use the same 76,800 bytes of VRAM, so gfx_checksum means the
   same in both. Lines are Bresenham's walk, the same everywhere, so a
   picture's checksum is the same on the X16 and on a PC (gfx_host.c).

   Each routine is one function that looks at the mode itself, not a
   table of pointers: on the 6502 a direct call is smaller and faster at
   every call site. */
#ifndef GFX_H
#define GFX_H

#include <stdbool.h>
#include <stdint.h>

#include "gfx_place.h"

#define GFX_WIDTH 320
#define GFX_HEIGHT 240
#define GFX_HIRES_WIDTH 640
#define GFX_HIRES_HEIGHT 480
#define GFX_BYTES 76800u /* the bitmap in either mode */
enum { GFX_LORES, GFX_HIRES };

extern uint8_t gfx_m; /* GFX_LORES or GFX_HIRES (gfx_set_mode sets it) */
static inline uint16_t gfx_width(void) { return gfx_m ? GFX_HIRES_WIDTH : GFX_WIDTH; }
static inline uint16_t gfx_height(void) { return gfx_m ? GFX_HIRES_HEIGHT : GFX_HEIGHT; }
static inline uint8_t gfx_mode_get(void) { return gfx_m; }

/* Switch to GFX_LORES or GFX_HIRES: VERA is set up and the screen
   cleared to colour 0, then GFX_ON_MODE(m) runs (gfx_place.h). On the
   X16, 320x240 is the KERNAL's screen mode $80 as it was when gfx_set_mode
   was first called (its layer 0 is kept and put back); 640x480 changes
   only layer 0 and the scale, so the text layer becomes 80x60. */
void gfx_set_mode(uint8_t m);
void gfx_clear(uint8_t color);
void gfx_plot(int16_t x, int16_t y, uint8_t color);
void gfx_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color);

/* nonzero: gfx_plot and gfx_line XOR their colour into the pixels
   instead of setting them (the same line again takes it away). Lo-res
   XORs the colour number; hi-res the pixel's 2-bit value with the
   colour's pattern. GFX_XOR_TAIL leaves out a line's first pixel (a
   moving turtle's trail: each piece starts where the last ended, and
   XORing that pixel twice would take it away). Whoever sets it clears
   it after. */
#define GFX_XOR 1
#define GFX_XOR_TAIL 2
extern uint8_t gfx_xor;

/* 640x480's four colours: the palette entries whose colours to copy to
   240-243 (now, if GFX_HIRES, and whenever it starts); and dithering on
   or off. Both last until changed. While GFX_HIRES is on (hires_on),
   entries 240-243 show the four, and their own colours wait in
   hires_saved (a program's palette commands should use those for
   240-243 meanwhile); hires_chosen is the four as given. */
void gfx_hires_colors(const uint8_t c[4]);
void gfx_dither(bool on);
extern bool hires_on;
extern uint16_t hires_saved[4];
extern uint8_t hires_chosen[4];

/* Adler-style checksum of every pixel byte in order (s1 = sum of the
   bytes, s2 = sum of the running s1, both mod 2^16; s2 << 16 | s1).
   0 for a blank (all colour 0) screen. */
uint32_t gfx_checksum(void);

/* ---- the fill helpers (GFX_FILL) ----------------------------------------
   For a flood fill. In GFX_FILL_BANK (if it is defined): call them from
   code in that bank. */
uint8_t gfx_read(int16_t x, int16_t y); /* 0 off the screen */
/* a run of pixels x0..x1 (inclusive) on row y, clipped */
void gfx_span(int16_t x0, int16_t x1, int16_t y, uint8_t color);
/* a filled rectangle, corners (x0, y0) and (x1, y1) inclusive, in either
   order, clipped (a span a row; never XORed) */
void gfx_rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color);
/* from x towards end (either way, end included), how many pixels come
   before the first that is colour (want true) or isn't (want false);
   all of them (|end - x| + 1) if none. x, end and y must be on the
   screen. Far faster than gfx_read for each pixel. */
uint16_t gfx_scan(int16_t x, int16_t end, int16_t y, uint8_t color, bool want);
/* does drawing in `color` leave some pixels reading as `old`? Is
   `color` drawn as one colour throughout? (Lo-res: leaves is color ==
   old, solid always.) */
bool gfx_leaves(uint8_t color, uint8_t old);
bool gfx_solid(uint8_t color);
/* the flood fill (gfx_flood.c, with GFX_FILL, in GFX_FILL_BANK): from
   pixel x, y (on the screen), every pixel of its colour joined to it
   across, up or down painted in pen (a dither pattern in 640x480 for a
   pen that isn't one of the four). The pixels waiting are the program's
   store (GFX_FLOOD_PUSH ..., gfx_place.h) or arrays of GFX_FLOOD_PIXELS
   pixels and GFX_FLOOD_RUNS runs (256 each by default): a fill that
   would need more leaves the rest unpainted. */
void gfx_flood(int16_t x, int16_t y, uint8_t pen);
/* text (gfx_text.c, with GFX_FILL): n characters of s in the X16's 8x8
   ISO font, in colour pen, the first one's bottom left pixel at (x, y),
   across the screen; what is off it left out. s must be readable from
   GFX_TEXT_BANK (resident, or in it). */
void gfx_text(int16_t x, int16_t y, const char *s, uint8_t n, uint8_t pen);
/* a polygon filled (gfx_poly.c, with GFX_FILL): n points (GFX_POLY_X(i),
   GFX_POLY_Y(i): gfx_poly_x and gfx_poly_y unless the program keeps
   them), even-odd, in colour pen; no outline */
#if !defined(GFX_POLY_POINTS)
#define GFX_POLY_POINTS 128
#endif
void gfx_poly(uint16_t n, uint8_t pen);
#if !defined(GFX_POLY_X)
extern int16_t gfx_poly_x[GFX_POLY_POINTS], gfx_poly_y[GFX_POLY_POINTS];
#endif

#endif
