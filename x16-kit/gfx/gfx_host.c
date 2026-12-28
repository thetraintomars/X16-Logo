/* gfx_host.c — gfx on a PC, for tests: VRAM as an array that gfx_io.h
   reads and writes, so the drawing code is the X16's own and a picture's
   gfx_checksum is the same. Part of x16-kit (MIT licence; see README.md).
   The program supplies gfx_host_pal[256], the palette it starts with
   (X16 Logo's host build has VERA's default one). Not for the X16. */
#if !defined(__mos__)
#include "gfx.h"
#include "gfx_io.h"

uint8_t gfx_host_vram[GFX_BYTES];
uint32_t gfx_host_vr;
int8_t gfx_host_vr_step;
#endif
