/* sprite_config.h — the example's settings for x16-kit/sprite: 16 KB of
   VRAM for images (from $10000, away from the 320x240 text screen).
   Part of x16-kit (MIT licence; see ../README.md). */
#define SPRITE_VRAM_FIRST 0x10000UL
#define SPRITE_VRAM_END 0x14000UL
/* the motion example (move.c): 8 slots, sprites 1-8; with MOVE_UP, X16
   Logo's way: y up the screen, the origin mid-screen (move.h), sprites
   centred on their pixel, the wraps noted */
#define SPRITE_MOTION_N 8
#define SPRITE_MOTION_FIRST 1
#if defined(MOVE_SIZED)
#define SPRITE_MOTION_SIZED 1   /* each slot its sprite's size (Forth's way) */
#endif
#if defined(MOVE_UP)
#define SPRITE_MOTION_Y_UP 1
#define SPRITE_MOTION_OFFSET 8
#define SPRITE_MOTION_WRAP_NOTES 1
#endif
