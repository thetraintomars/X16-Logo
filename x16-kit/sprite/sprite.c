/* sprite.c — VERA's sprites (sprite.h): their attributes and images,
   resident; the same logic on a PC, where the bytes go to arrays
   (sprite_host_attr, sprite_host_vram) instead of VERA. Part of x16-kit
   (MIT licence; see README.md). From X16 Logo's hal/x16/sprite.c. */
#include "sprite.h"

#define VRAM_ATTR 0x1FC00UL /* the attributes: 8 bytes a sprite */

#if defined(__mos__)
#include <cx16.h>

#if !defined(RAM_BANK)
#define RAM_BANK (*(volatile uint8_t *)0x00)
#endif

/* data port 0 at VRAM address a, stepping by 1 (or not) */
static void at(uint32_t a, bool step)
{
    VERA.control = 0; /* ADDRSEL 0 */
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)((a >> 16) & 1) | (step ? VERA_INC_1 : VERA_INC_0);
}
#define PUT(v) (VERA.data0 = (v))
#define GET() (VERA.data0)
static void sprites_on(bool on) { vera_sprites_enable(on); }
#else
#include <string.h>

uint8_t sprite_host_attr[SPRITES][8];
uint8_t sprite_host_vram[0x20000];
static uint32_t host_at;
static bool host_step;
static void at(uint32_t a, bool step)
{
    host_at = a;
    host_step = step;
}
static void host_put(uint8_t v)
{
    if (host_at >= VRAM_ATTR && host_at < VRAM_ATTR + SPRITES * 8)
        ((uint8_t *)sprite_host_attr)[host_at - VRAM_ATTR] = v; /* (1 KB in a row) */
    else if (host_at < sizeof sprite_host_vram)
        sprite_host_vram[host_at] = v;
    host_at += host_step;
}
static uint8_t host_get(void)
{
    uint8_t v = host_at >= VRAM_ATTR && host_at < VRAM_ATTR + SPRITES * 8
                    ? ((uint8_t *)sprite_host_attr)[host_at - VRAM_ATTR]
                    : host_at < sizeof sprite_host_vram ? sprite_host_vram[host_at] : 0;
    host_at += host_step;
    return v;
}
#define PUT(v) host_put(v)
#define GET() host_get()
static void sprites_on(bool on) { (void)on; }
#endif

void sprite_put(uint8_t n, uint16_t image, int16_t x, int16_t y, uint8_t b6, uint8_t b7)
{
    at(VRAM_ATTR + (uint16_t)n * 8, true);
    PUT((uint8_t)image);                                                      /* address 12:5 */
    PUT((uint8_t)((image & SPR_8BPP ? 0x80 : 0) | ((image >> 8) & 0x0F)));    /* 16:13, 8 bpp */
    PUT((uint8_t)x);
    PUT((uint8_t)((uint16_t)x >> 8) & 3);
    PUT((uint8_t)y);
    PUT((uint8_t)((uint16_t)y >> 8) & 3);
    PUT(b6);
    PUT(b7);
}

void sprite_move(uint8_t n, int16_t x, int16_t y)
{
    at(VRAM_ATTR + (uint16_t)n * 8 + 2, true);
    PUT((uint8_t)x);
    PUT((uint8_t)((uint16_t)x >> 8) & 3);
    PUT((uint8_t)y);
    PUT((uint8_t)((uint16_t)y >> 8) & 3);
}

void sprite_image(uint8_t n, uint16_t image)
{
    at(VRAM_ATTR + (uint16_t)n * 8, true);
    PUT((uint8_t)image);
    PUT((uint8_t)((image & SPR_8BPP ? 0x80 : 0) | ((image >> 8) & 0x0F)));
}

/* byte k of sprite n's attributes: the bits in keep kept, set added */
static void change(uint8_t n, uint8_t k, uint8_t keep, uint8_t set)
{
    uint32_t a = VRAM_ATTR + (uint16_t)n * 8 + k;
    at(a, false);
    uint8_t v = GET();
    at(a, false);
    PUT((uint8_t)((v & keep) | set));
}

void sprite_depth(uint8_t n, uint8_t depth) { change(n, 6, 0xF3, (uint8_t)((depth & 3) << 2)); }
void sprite_flip(uint8_t n, uint8_t flip) { change(n, 6, 0xFC, (uint8_t)(flip & 3)); }
void sprite_mask(uint8_t n, uint8_t mask) { change(n, 6, 0x0F, (uint8_t)(mask << 4)); }
void sprite_size(uint8_t n, uint8_t w, uint8_t h) { change(n, 7, 0x0F, (uint8_t)((h & 3) << 6 | (w & 3) << 4)); }
void sprite_palette(uint8_t n, uint8_t pal) { change(n, 7, 0xF0, (uint8_t)(pal & 15)); }

void sprite_get(uint8_t n, uint8_t attr[8])
{
    at(VRAM_ATTR + (uint16_t)n * 8, true);
    for (uint8_t k = 0; k < 8; k++)
        attr[k] = GET();
}

/* every sprite off: byte 6 (mask, depth, flips) 0 in each, VERA
   stepping 8 bytes at a time */
static void all_off(void)
{
#if defined(__mos__)
    VERA.control = 0;
    VERA.address = (uint16_t)(VRAM_ATTR + 6);
    VERA.address_hi = (uint8_t)(VRAM_ATTR >> 16) | VERA_INC_8;
    for (uint8_t n = 0; n < SPRITES; n++)
        VERA.data0 = 0;
#else
    for (uint8_t n = 0; n < SPRITES; n++)
        sprite_host_attr[n][6] = 0;
#endif
}

void sprite_init(void)
{
    all_off();
    sprites_on(true);
}

void sprite_shutdown(void)
{
    all_off();
    sprites_on(false);
}

void sprite_load(uint32_t vram, const uint8_t *src, uint16_t n)
{
    at(vram, true);
    while (n--)
        PUT(*src++);
}

#if defined(__mos__)
/* noinline: it switches RAM banks, so it must stay resident */
__attribute__((noinline)) void sprite_load_bank(uint32_t vram, uint8_t bank, uint16_t from,
                                                uint16_t n)
{
    uint8_t saved = RAM_BANK;
    const uint8_t *src = (const uint8_t *)0xA000;
    while (from >= 0x2000) { /* (an offset past the first bank) */
        from = (uint16_t)(from - 0x2000);
        ++bank;
    }
    src += from;
    RAM_BANK = bank;
    at(vram, true);
    while (n--) {
        PUT(*src++);
        if (src == (const uint8_t *)0xC000) { /* on into the next bank */
            src = (const uint8_t *)0xA000;
            RAM_BANK++;
        }
    }
    RAM_BANK = saved;
}

/* the other way: n bytes of VRAM from vram into RAM bank `bank` from
   $A000 on, on into the next banks (a program keeping images while it
   uses their VRAM for something else) */
__attribute__((noinline)) void sprite_save_bank(uint32_t vram, uint8_t bank, uint16_t n)
{
    uint8_t saved = RAM_BANK;
    volatile uint8_t *dst = (volatile uint8_t *)0xA000;
    RAM_BANK = bank;
    at(vram, true);
    while (n--) {
        *dst++ = GET();
        if (dst == (volatile uint8_t *)0xC000) {
            dst = (volatile uint8_t *)0xA000;
            RAM_BANK++;
        }
    }
    RAM_BANK = saved;
}
#else
void sprite_save_bank(uint32_t vram, uint8_t bank, uint16_t n)
{
    (void)vram;
    (void)bank;
    (void)n;
}
void sprite_load_bank(uint32_t vram, uint8_t bank, uint16_t from, uint16_t n)
{
    (void)vram;
    (void)bank;
    (void)from;
    (void)n; /* (a PC has no RAM banks: a test loads from RAM) */
}
#endif

/* ---- collisions ---- */

#if defined(__mos__)
extern volatile uint8_t spr_hits; /* sprite_task.S */
#else
static uint8_t spr_hits;
#endif

uint8_t sprite_hits(bool take)
{
#if defined(__mos__)
    __asm__ volatile("sei" ::: "memory");
#endif
    uint8_t h = spr_hits;
    if (take)
        spr_hits = 0;
#if defined(__mos__)
    __asm__ volatile("cli" ::: "memory");
#endif
    return h;
}

/* sprite n's box: its top-left pixel, size, and shown */
static bool box(uint8_t n, int16_t *x, int16_t *y, int16_t *w, int16_t *h)
{
    uint8_t a[8];
    sprite_get(n, a);
    int16_t px = (int16_t)(a[2] | (a[3] & 3) << 8), py = (int16_t)(a[4] | (a[5] & 3) << 8);
    *x = SPR_SIGNED(px); /* 10 bits */
    *y = SPR_SIGNED(py);
    *w = (int16_t)(8 << ((a[7] >> 4) & 3));
    *h = (int16_t)(8 << ((a[7] >> 6) & 3));
    return (a[6] & 0x0C) != 0;
}

bool sprite_overlap(uint8_t a, uint8_t b)
{
    int16_t ax, ay, aw, ah, bx, by, bw, bh;
    if (!box(a, &ax, &ay, &aw, &ah) || !box(b, &bx, &by, &bw, &bh))
        return false;
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

uint8_t sprite_hit(uint8_t n, uint8_t first, uint8_t last)
{
    for (uint8_t m = first; m <= last && m < SPRITES; m++) {
        if (m != n && sprite_overlap(n, m))
            return m;
        if (m == SPRITES - 1)
            break;
    }
    return SPRITES;
}

#if !defined(__mos__)
void sprite_host_frame(void)
{
    for (uint8_t a = 0; a < SPRITES; a++) {
        uint8_t ma = (uint8_t)(sprite_host_attr[a][6] >> 4);
        if (!ma)
            continue;
        for (uint8_t b = (uint8_t)(a + 1); b < SPRITES; b++) {
            uint8_t m = (uint8_t)(ma & (sprite_host_attr[b][6] >> 4));
            if (m && sprite_overlap(a, b))
                spr_hits |= m;
        }
    }
}
void sprite_task(void) {}
#endif

#if defined(SPRITE_VRAM_FIRST)
static uint32_t next_free = SPRITE_VRAM_FIRST;
bool sprite_alloc(uint16_t bytes, uint16_t *image)
{
    uint32_t size = ((uint32_t)bytes + 31) & ~31UL;
    if (next_free + size > SPRITE_VRAM_END)
        return false;
    *image = (uint16_t)(next_free >> 5);
    next_free += size;
    return true;
}
void sprite_alloc_reset(void) { next_free = SPRITE_VRAM_FIRST; }
#else
bool sprite_alloc(uint16_t bytes, uint16_t *image)
{
    (void)bytes;
    (void)image;
    return false;
}
void sprite_alloc_reset(void) {}
#endif
