/* sprite.h — VERA's 128 sprites for the Commander X16: their attributes,
   whole or one at a time, and their images in VRAM. Part of x16-kit (MIT
   licence; see README.md). Settings: sprite_place.h. On a PC,
   sprite_host.c keeps the same attribute bytes (and VRAM for images), so
   a program's tests compare them with the X16's. */
#ifndef SPRITE_H
#define SPRITE_H

#include <stdbool.h>
#include <stdint.h>

#include "sprite_place.h"

#define SPRITES 128
/* a size, each way */
enum { SPR_SIZE8, SPR_SIZE16, SPR_SIZE32, SPR_SIZE64 };
/* the depth: off (not drawn), behind both layers, between them, in front */
enum { SPR_OFF, SPR_BACK, SPR_MIDDLE, SPR_FRONT };
#define SPR_FLIP_H 1
#define SPR_FLIP_V 2
/* a place as VERA keeps it (10 bits, 0-1023) as a pixel: up to 959 on
   (a 640-pixel screen and past it), from 960 a sprite up to 64 pixels
   off the left or top (-64 to -1) */
#define SPR_SIGNED(v) ((int16_t)((v) >= 960 ? (int16_t)(v) - 1024 : (int16_t)(v)))
#define SPR_8BPP 0x8000u /* in an image: 8 bits a pixel (else 4) */

/* An image is its VRAM address / 32 (images are 32-byte aligned), with
   SPR_8BPP for 256 colours. Places are the sprite's top-left pixel, -512
   .. 511 (VERA's 10 bits: off the screen to the left or top is fine).

   sprite_init: sprites on, every one off (depth SPR_OFF).
   sprite_shutdown: every one off, sprites off (before BASIC).
   sprite_put: all of sprite n at once (the fastest way): image, place,
     and the two attribute bytes SPR_B6 (collision mask 0-15, depth,
     flips) and SPR_B7 (width and height SPR_SIZE*, palette offset 0-15).
   sprite_move: only the place. sprite_image, sprite_depth, sprite_flip,
     sprite_mask, sprite_size, sprite_palette: one thing (the rest read
     back from VERA and kept).
   sprite_get: sprite n's 8 attribute bytes, as VERA has them.
   sprite_load: n bytes from RAM into VRAM at vram. sprite_load_bank: n
     bytes from RAM bank bank, from $A000 + from on (and into the banks
     after, past $BFFF), into VRAM; the RAM bank is put back.
   sprite_alloc: bytes of the VRAM set aside (SPRITE_VRAM_FIRST ..
     SPRITE_VRAM_END), rounded up to 32, as an image (its address / 32),
     or false if none is left; never freed (sprite_alloc_reset starts
     again). */
#define SPR_B6(mask, depth, flip) ((uint8_t)((mask) << 4 | (depth) << 2 | (flip)))
#define SPR_B7(w, h, pal) ((uint8_t)((h) << 6 | (w) << 4 | (pal)))
void sprite_init(void);
void sprite_shutdown(void);
void sprite_put(uint8_t n, uint16_t image, int16_t x, int16_t y, uint8_t b6, uint8_t b7);
void sprite_move(uint8_t n, int16_t x, int16_t y);
void sprite_image(uint8_t n, uint16_t image);
void sprite_depth(uint8_t n, uint8_t depth);
void sprite_flip(uint8_t n, uint8_t flip);
void sprite_mask(uint8_t n, uint8_t mask);
void sprite_size(uint8_t n, uint8_t w, uint8_t h);
void sprite_palette(uint8_t n, uint8_t pal);
void sprite_get(uint8_t n, uint8_t attr[8]);
void sprite_load(uint32_t vram, const uint8_t *src, uint16_t n);
void sprite_load_bank(uint32_t vram, uint8_t bank, uint16_t from, uint16_t n);
/* and back: n bytes of VRAM from vram into RAM bank `bank` from $A000
   on (resident) */
void sprite_save_bank(uint32_t vram, uint8_t bank, uint16_t n);
bool sprite_alloc(uint16_t bytes, uint16_t *image);
void sprite_alloc_reset(void);

/* Collisions.
   VERA's: each sprite has a 4-bit collision mask (SPR_B6, sprite_mask);
   each frame VERA ANDs the masks of every two shown sprites whose
   pixels overlap (not their transparent ones) and the 60 Hz task
   (sprite_task.S, for the program's vs_tasks) gathers them.
   sprite_hits: the mask bits that collided since they were last taken
   (take: taken now), 0 if none. Which sprites: give each kind its own
   bit (player 1, enemies 2, shots 4 ...).
   By boxes (the program's call, any time): sprite_overlap, true if
   sprites a and b are both shown and their rectangles (place and size)
   overlap; sprite_hit, the first of sprites first..last (not n) that
   overlaps n so, or SPRITES if none. */
uint8_t sprite_hits(bool take);
bool sprite_overlap(uint8_t a, uint8_t b);
uint8_t sprite_hit(uint8_t n, uint8_t first, uint8_t last);
void sprite_task(void);

#if !defined(__mos__)
/* on a PC: the attribute bytes (as VERA's, 8 a sprite) and VRAM; and a
   frame of VERA's collisions, worked out by boxes (the PC has no
   pixels: shown sprites whose rectangles overlap), into sprite_hits */
extern uint8_t sprite_host_attr[SPRITES][8];
extern uint8_t sprite_host_vram[0x20000];
void sprite_host_frame(void);
#endif

#endif
