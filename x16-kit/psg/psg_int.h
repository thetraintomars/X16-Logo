/* psg_int.h — what psg.c and psg_voices.c share on the X16: the PSG's
   place in VRAM, data port 0 pointed at it, interrupts off and on. Not
   part of the API. Part of x16-kit (MIT licence; see README.md). */
#ifndef PSG_INT_H
#define PSG_INT_H

#include <cx16.h>
#include <stdint.h>

#define VRAM_PSG 0x1F9C0UL /* 4 bytes per voice */
#define PSG_SEI() __asm__ volatile("sei" ::: "memory")
#define PSG_CLI() __asm__ volatile("cli" ::: "memory")

/* data port 0 at VRAM address a, with VERA's auto-step step */
static inline void psg_at(uint32_t a, uint8_t step)
{
    VERA.control = 0; /* ADDRSEL 0 */
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)((a >> 16) & 1) | step;
}

#endif
