# sprite — VERA's sprites for the Commander X16

**Status (2026-12-29): the plan, from Tim's choices** (a full sprite
module, not only Logo's; sprites that move by themselves in this work
too). X16 Logo's turtles (x16-kit/turtle's sprites, Logo's motion task)
move onto it with every test, picture checksum and benchmark as before;
X16 Forth gets the full set. **Step 1 done:** the sprite layer, and
x16-kit/turtle's sprites built on it (Logo: the same tests, resident
RAM 3 bytes more, circle_st's speed the same). **Step 2 done:**
collisions, VERA's (gathered by a 60 Hz task) and by boxes; Logo
unchanged (its WHEN [touching] stays its own). Step 3, motion, is next.

## What exists now

| Part | Where | What it does |
|---|---|---|
| The turtles' sprites | x16-kit/turtle `turtle_sprite.c` | sprites 1-32, 16x16 only: the turtle's 36 images (4 bpp), the triangle's 18, 32 shapes (8 bpp, 256 bytes each) at fixed VRAM places; `spr_set` writes all 8 attribute bytes |
| Turtles that move by themselves | Logo `services/motion.c`, `motion_res.c`, `x16/motion.s` (611 lines) | a velocity per turtle (8.16 steps a frame), the 60 Hz task moving them and their sprites, WRAP/WINDOW/FENCE, trails noted for Logo to draw; its table in RAM bank 5, shared with WHEN's events and each sprite's place (TOUCHING) |
| Collisions | Logo `services/when.c`, `motion.s` | WHEN [touching a b] by distance between sprite centres, checked by the task |

VERA has more: 128 sprites, 8 to 64 pixels each way, 4 or 8 bpp, images
anywhere in VRAM (32-byte aligned), horizontal and vertical flips,
z-depth (off, behind both layers, between, in front), a palette offset,
and a 4-bit collision mask, which VERA ANDs between overlapping sprites
each frame and reports in its interrupt status.

## Steps

1. **The sprite layer** (x16-kit/sprite): all 128 sprites' attributes,
   whole (one call writing the 8 bytes, as fast as the turtle's now) or
   one thing at a time (place, image, size, depth, flips, palette
   offset, collision mask, read back from VERA); images into VRAM from
   RAM or a RAM bank, and a simple allocator for VRAM a program sets
   aside for them. A PC stand-in keeps the same 1 KB of attributes, so a
   test compares them byte for byte with what the X16 reads back.
   x16-kit/turtle's sprites become a user of it (its 16x16 images at
   their places); Logo builds as before.
2. **Collisions:** VERA's (the collision masks; the 60 Hz task reads the
   interrupt status and keeps which masks collided this frame), and
   by boxes (which two sprites overlap, for sprites without masks or
   to know which ones), on the program's call.
3. **Motion** (x16-kit/sprite's task): a velocity per sprite (8.16
   pixels a frame), the task adding it and moving the sprite, at the
   edges wrap, stop or bounce, the position read back exactly. Logo's
   turtles' motion becomes a user of it (their fix16 steps, the edge
   modes, and the trails noted for Logo to draw, through hooks, as the
   turtle engine's); its WHEN events stay Logo's.
4. **Forth's words:** sprites by number (1-127; 0 is the mouse's, 1 the
   turtle's while it is shown): images (from data space into VRAM),
   size, place, show and hide, depth, flips, palette, collisions,
   velocity; and the turtle's own (SETSHAPE, PUTSH, GETSH, Logo's).

## Choices made (say if any should change)

- Sprite numbers are VERA's (0-127); the kit reserves none, the program
  does (Logo: 0 the mouse, 1-32 turtles; Forth the same, 33-127 free).
- Places are a sprite's top-left pixel, as VERA's (Logo's turtles stay
  centred on their pixel, by the turtle layer).
- VRAM for images is the program's to set aside (its own map); the kit
  hands it out in 32-byte units and never frees (a program reloads
  everything to start again).
- Steps 1-3 keep Logo's behaviour exactly; anything new is the kit's.

## The API (sprite.h; step 1)

| | |
|---|---|
| `sprite_init()`, `sprite_shutdown()` | sprites on, every one off; every one off, sprites off |
| `sprite_put(n, image, x, y, b6, b7)` | all of sprite n (0-127) at once: an image (VRAM address / 32, with `SPR_8BPP`), its top-left pixel, `SPR_B6(mask, depth, flip)`, `SPR_B7(w, h, palette)` |
| `sprite_move`, `sprite_image`, `sprite_depth`, `sprite_flip`, `sprite_mask`, `sprite_size`, `sprite_palette` | one thing (the rest read back from VERA) |
| `sprite_get(n, attr)` | its 8 attribute bytes, as VERA has them |
| `sprite_load(vram, src, n)`, `sprite_load_bank(vram, bank, from, n)` | images into VRAM, from RAM or a RAM bank (resident) |
| `sprite_alloc(bytes, &image)`, `sprite_alloc_reset()` | VRAM the program set aside (`SPRITE_VRAM_FIRST`, `SPRITE_VRAM_END`), 32 bytes at a time |
| `SPR_SIZE8 .. SPR_SIZE64`, `SPR_OFF SPR_BACK SPR_MIDDLE SPR_FRONT`, `SPR_FLIP_H SPR_FLIP_V` | |
| `sprite_hits(take)` | VERA's collisions (step 2): the mask bits that collided since last taken; a 60 Hz task (`sprite_task`, for the program's `vs_tasks`) gathers them each frame from VERA's interrupt status |
| `sprite_overlap(a, b)`, `sprite_hit(n, first, last)` | by boxes: two shown sprites' rectangles overlap; the first of a range that overlaps n (`SPRITES` if none) |
| `sprite_host_attr`, `sprite_host_vram`, `sprite_host_frame()` | on a PC: the same bytes, for tests; a frame's collisions worked out by boxes |

VERA compares pixels (transparent ones never collide) and reports only
which mask bits met, not which sprites: give each kind of sprite its own
bit (the player 1, enemies 2, shots 4 ...), then `sprite_hit` finds
which. VERA sets the bits again every frame the sprites still overlap,
whether or not its sprite-collision interrupt is enabled (seen in
x16emu, which the task relies on).

## Files

| File | What |
|---|---|
| `sprite.h`, `sprite_place.h` | the API; the settings |
| `sprite.c` | the sprites (X16 and PC: the same logic, VERA's bytes or the arrays), collisions by boxes |
| `sprite_task.S` | the 60 Hz task gathering VERA's collisions (X16) |
| `example/show.c`, `example/show.h`, `example/sprite_config.h`, `example/tasks.s` | images allocated and loaded, sprites set whole and a thing at a time, then every sprite's attributes and the images read back; then collisions: overlapping, apart, masks that share no bit, a sprite off |
| `test/test_sprite.c` | the same on a PC: both must print `example/tests/show.expected` |
| `test.sh` | both (`make kit-test` in X16 Logo) |

Needs x16-kit/vsync on the X16 for the collisions' task.
