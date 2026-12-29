/* console_io.h — the five things the console does with VERA, so the same
   code runs on a PC for tests: video memory as a byte stream (seek with a
   step, put, get), a row copied, and the text layer's map, stride and
   font. X16: inline, straight to VERA. PC: console_host.c's array. Part
   of x16-kit (MIT licence; see README.md). */
#ifndef CONSOLE_IO_H
#define CONSOLE_IO_H

#include <stdint.h>

#define CON_INC_0 0
#define CON_INC_1 (1 << 4)
#define CON_INC_2 (2 << 4)

#if defined(__mos__)
#include <cx16.h>
static inline void io_seek(uint32_t a, uint8_t inc)
{
    VERA.control = 0;
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)((a >> 16) & 1) | inc;
}
#define io_put(v) (VERA.data0 = (v))
#define io_get() (VERA.data0)
/* n bytes from src to dst, stepping by 1 (data port 0 reads, port 1 writes) */
static inline void io_copy(uint32_t src, uint32_t dst, uint8_t n)
{
    VERA.control = 1; /* ADDRSEL = 1: port 1 */
    VERA.address = (uint16_t)dst;
    VERA.address_hi = (uint8_t)((dst >> 16) & 1) | CON_INC_1;
    VERA.control = 0;
    VERA.address = (uint16_t)src;
    VERA.address_hi = (uint8_t)((src >> 16) & 1) | CON_INC_1;
    while (n--)
        VERA.data1 = VERA.data0;
}
static inline uint32_t io_map(void) { return (uint32_t)VERA.layer1.mapbase << 9; }
static inline uint16_t io_stride(void) { return (uint16_t)(32u << ((VERA.layer1.config >> 4) & 3)) * 2u; }
static inline uint32_t io_font(void) { return (uint32_t)(VERA.layer1.tilebase & 0xFC) << 9; }
static inline void io_layers_on(void) { vera_layer_enable(3); }
#else
/* a PC: VRAM as an array, the text map at $1B000, 128 cells a row */
extern uint8_t con_host_vram[0x20000];
extern uint32_t con_host_at;
extern uint8_t con_host_step;
static inline void io_seek(uint32_t a, uint8_t inc)
{
    con_host_at = a;
    con_host_step = (uint8_t)(inc >> 4);
}
static inline void io_put(uint8_t v)
{
    con_host_vram[con_host_at & 0x1FFFF] = v;
    con_host_at += con_host_step;
}
static inline uint8_t io_get(void)
{
    uint8_t v = con_host_vram[con_host_at & 0x1FFFF];
    con_host_at += con_host_step;
    return v;
}
static inline void io_copy(uint32_t src, uint32_t dst, uint8_t n)
{
    while (n--)
        con_host_vram[dst++ & 0x1FFFF] = con_host_vram[src++ & 0x1FFFF];
}
static inline uint32_t io_map(void) { return 0x1B000UL; }
static inline uint16_t io_stride(void) { return 256; }
static inline uint32_t io_font(void) { return 0x1F000UL; }
static inline void io_layers_on(void) {}
#endif

#endif
