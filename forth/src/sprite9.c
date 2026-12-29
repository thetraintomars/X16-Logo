/* sprite9.c — the sprite words that don't move sprites, in bank 9
   (SYS9_BANK, with the song words, where there was room; bank 16 has
   the rest, with the motion: sys16.c, which says what every sprite word
   does). sys_dispatch16 starts the sprites, then passes these on
   through main.c's sys9s_far: SPRITE-LOAD SPRITE-IMAGE SPRITE-BPP
   SPRITE-POS SPRITE-SHOW SPRITE-HIDE SPRITE-DEPTH SPRITE-FLIP
   SPRITE-PALETTE SPRITE-MASK SPRITE-HITS SPRITE-OVERLAP? SPRITE-HIT,
   over x16-kit/sprite (resident). */
#pragma clang section text = ".bank9.text" rodata = ".bank9.rodata"

#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"
#include "sprite.h"
#include "vsync.h"

__attribute__((noinline)) static uint8_t pop_n(uint8_t hi)
{
    uint16_t n = pop();
    if (n > hi)
        f_abort(ERR_RANGE);
    return (uint8_t)n;
}

__attribute__((noinline)) static void push_flag(bool f) { push(f ? 0xFFFF : 0); }

/* sprite n's image now: VRAM / 32, with SPR_8BPP */
__attribute__((noinline)) static uint16_t image_of(uint8_t n)
{
    uint8_t a[8];
    sprite_get(n, a);
    return (uint16_t)(a[0] | (a[1] & 0x0F) << 8 | (a[1] & 0x80 ? SPR_8BPP : 0));
}

/* a place: 10 bits, as x16-kit/sprite's SPR_SIGNED (-64 to 959) */
__attribute__((noinline)) static void push10(uint8_t lo, uint8_t hi)
{
    push((uint16_t)SPR_SIGNED((uint16_t)(lo | (hi & 3) << 8)));
}

/* SPRITE-LOAD's copy: data space from a; below $A000 resident RAM,
   from it the data bank */
static void load(uint32_t vram, uint16_t a, uint16_t u)
{
    if (a < 0xA000) {
        uint16_t k = (uint16_t)(0xA000 - a) < u ? (uint16_t)(0xA000 - a) : u;
        sprite_load(vram, (const uint8_t *)a, k);
        vram += k;
        a = (uint16_t)(a + k);
        u = (uint16_t)(u - k);
    }
    if (u)
        sprite_load_bank(vram, DATA_BANK, (uint16_t)(a - 0xA000), u);
}

BANKED_ENTRY void sprite_dispatch9(uint8_t id)
{
    if (id == X_SPRLOAD) {
        uint16_t u = pop(), addr = pop(), image;
        if (!sprite_alloc(u, &image))
            f_abort(ERR_SPRITE);
        load((uint32_t)image << 5, addr, u);
        push(image);
        return;
    }
    if (id == X_SPRHITS) {
        vs_install(); /* VERA's collisions gathered (once; later calls return) */
        push(sprite_hits(true));
        return;
    }
    uint8_t n = pop_n(SPRITES - 1), a[8];
    switch (id) {
    case X_SPRIMAGE:
        sprite_image(n, (uint16_t)((pop() & 0x0FFF) | (image_of(n) & SPR_8BPP)));
        break;
    case X_SPRBPP: {
        uint16_t b = pop();
        if (b != 4 && b != 8)
            f_abort(ERR_RANGE);
        sprite_image(n, (uint16_t)((image_of(n) & 0x0FFF) | (b == 8 ? SPR_8BPP : 0)));
        break;
    }
    case X_SPRPOS:
        sprite_get(n, a);
        push10(a[2], a[3]);
        push10(a[4], a[5]);
        break;
    case X_SPRSHOW:
    case X_SPRHIDE:
        sprite_depth(n, id == X_SPRSHOW ? SPR_FRONT : SPR_OFF);
        break;
    case X_SPRDEPTH:
        sprite_depth(n, pop_n(3));
        break;
    case X_SPRFLIP:
        sprite_flip(n, pop_n(3));
        break;
    case X_SPRPALETTE:
        sprite_palette(n, pop_n(15));
        break;
    case X_SPRMASK:
        sprite_mask(n, pop_n(15));
        vs_install(); /* VERA's collisions gathered */
        break;
    case X_SPROVERLAPQ:
        push_flag(sprite_overlap(pop_n(SPRITES - 1), n));
        break;
    case X_SPRHIT: {
        uint8_t m = sprite_hit(n, 1, SPRITES - 1);
        push(m == SPRITES ? 0 : m);
        break;
    }
    }
}
