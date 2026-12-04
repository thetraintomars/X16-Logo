/* vera.h — small VERA helpers shared by the X16 HAL modules. */
#ifndef X16_VERA_H
#define X16_VERA_H

#include <cx16.h>
#include <stdint.h>

/* VRAM layout (see docs/PLAN.md section 5) */
#define VRAM_BITMAP     0x00000UL   /* 320x240x8bpp = 0x12C00 bytes        */
#define VRAM_TURTLE     0x13000UL   /* turtle sprite images (32-byte align) */
#define VRAM_PSG        0x1F9C0UL   /* PSG registers, 4 bytes per voice     */
#define VRAM_SPRATTR    0x1FC00UL   /* sprite attributes, 8 bytes each      */

/* Point data port 0 at a VRAM address with the given increment setting. */
static inline void vera_addr0(uint32_t addr, uint8_t incr)
{
    VERA.control = 0; /* ADDRSEL = 0 */
    VERA.address = (uint16_t)addr;
    VERA.address_hi = (uint8_t)((addr >> 16) & 1) | incr;
}

#endif
