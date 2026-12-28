/* gfx_io.h — the five routines all of gfx's drawing goes through: video
   memory as a stream of bytes, and the palette. Part of x16-kit (MIT
   licence; see README.md).

     vr_seek(a, step)  point at VRAM byte a; each vr_get / vr_put then
                       moves by step (VR_NEXT, VR_STAY, VR_BACK)
     vr_get, vr_put    read / write the byte there
     pal_get, pal_set  palette entry i, as 12-bit 0xRGB

   X16: VERA's data port 0 with its auto-step, and palette RAM at
   $1FA00; inline, so drawing costs what writing VERA by hand would.
   Anywhere else (a PC, for tests): gfx_host.c's arrays stand in for
   them, and the program supplies gfx_host_pal (its starting palette). A
   port to another machine supplies these five and gets all the drawing
   as is. */
#ifndef GFX_IO_H
#define GFX_IO_H

#include <stdint.h>

#define GFX_VRAM_BITMAP 0x00000UL   /* both modes' 76,800 bytes */

#if defined(__mos__)
#include <cx16.h>

#define VR_NEXT VERA_INC_1
#define VR_STAY VERA_INC_0
#define VR_BACK VERA_DEC_1
#define GFX_VRAM_PALETTE 0x1FA00UL

static inline void vr_seek(uint32_t a, uint8_t step)
{
    VERA.control = 0; /* ADDRSEL 0 */
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)((a >> 16) & 1) | step;
}
static inline uint8_t vr_get(void) { return VERA.data0; }
static inline void vr_put(uint8_t v) { VERA.data0 = v; }
static inline uint16_t pal_get(uint8_t i)
{
    uint8_t gb;
    vr_seek(GFX_VRAM_PALETTE + 2u * i, VR_NEXT);
    gb = VERA.data0;
    return (uint16_t)((uint16_t)VERA.data0 << 8 | gb);
}
static inline void pal_set(uint8_t i, uint16_t rgb)
{
    vr_seek(GFX_VRAM_PALETTE + 2u * i, VR_NEXT);
    VERA.data0 = (uint8_t)rgb;        /* green, blue */
    VERA.data0 = (uint8_t)(rgb >> 8); /* red */
}
#else
#define VR_NEXT 1
#define VR_STAY 0
#define VR_BACK 0xFF
extern uint8_t gfx_host_vram[];     /* GFX_BYTES: gfx_host.c */
extern uint16_t gfx_host_pal[256];  /* the program's */
extern uint32_t gfx_host_vr;        /* vr_seek's place and step */
extern int8_t gfx_host_vr_step;
static inline void vr_seek(uint32_t a, uint8_t step)
{
    gfx_host_vr = a;
    gfx_host_vr_step = (int8_t)step;
}
static inline uint8_t vr_get(void)
{
    uint8_t v = gfx_host_vram[gfx_host_vr];
    gfx_host_vr += (uint32_t)(int32_t)gfx_host_vr_step;
    return v;
}
static inline void vr_put(uint8_t v)
{
    gfx_host_vram[gfx_host_vr] = v;
    gfx_host_vr += (uint32_t)(int32_t)gfx_host_vr_step;
}
static inline uint16_t pal_get(uint8_t i) { return gfx_host_pal[i]; }
static inline void pal_set(uint8_t i, uint16_t rgb) { gfx_host_pal[i] = rgb; }
#endif

#endif
