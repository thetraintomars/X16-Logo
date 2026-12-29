/* sprite_motion.h — sprites that move by themselves: a velocity per
   sprite, added once a frame by a 60 Hz task (sprite_motion.S, on
   x16-kit/vsync), which moves the sprite and deals with the screen's
   edges. Part of x16-kit (MIT licence; see README.md). From X16 Logo's
   motion task (its turtles that move by themselves: SETSPEED,
   SETVELOCITY), which is now a user of it.

   The model. There are SPRITE_MOTION_N slots (at most 32); slot i is
   sprite SPRITE_MOTION_FIRST + i. Each has a position (16.16 fixed
   point: whole pixels, or whatever units the program's origin and
   direction make them), a velocity (8.16 a frame: up to +-127 a frame,
   7,620 a second) and flags. Once a frame, for every slot moving
   (SM_MOVING), the task:
     1. adds the velocity to the position;
     2. works out its pixel: round(x) + OX across, and down round(y) +
        OY (or OY - round(y) with SPRITE_MOTION_Y_UP: y up the screen);
     3. at the edges (a pixel outside 0..W-1, 0..H-1; with
        SPRITE_MOTION_SIZED, the whole sprite: below, its size), by the
        mode:
        WRAP: on at the other side (the position moves by W or H);
        STOP: it stays where it was, not moving, SM_STOPPED set;
        LIMIT: anywhere, but stops (SM_STOPPED) past +-8191 whole units;
        BOUNCE: the velocity across that edge turns round (it stays
        where it was that way), SM_BOUNCED set;
     4. with SM_SHOWN, puts the sprite there (its top left is the pixel
        less SPRITE_MOTION_OFFSET each way: 0, or half a sprite to
        centre it), and calls the program's hooks, if any.
   With SPRITE_MOTION_SIZED each slot has a size (sprite_motion_size),
   and the pixel is the sprite's top left (SPRITE_MOTION_OFFSET 0): STOP
   and BOUNCE keep the whole sprite on the screen, and WRAP takes it off
   one side whole before it comes on at the other (a period of W plus
   its width).
   W, H, OX, OY and the mode are one set for all slots
   (sprite_motion_screen). The task never draws; a program wanting
   trails notes them in a hook and draws them itself (X16 Logo does).

   The table. Each field is an array of SPRITE_MOTION_N bytes, so the
   task reaches slot i's field with one index register: field f at
   table + f * N + i. A program may set the fields' places (Logo keeps
   its own fields between them) and put the table in a RAM bank; the
   C functions below map it with interrupts off. */
#ifndef SPRITE_MOTION_H
#define SPRITE_MOTION_H

#include "sprite_place.h"

#if !defined(SPRITE_MOTION_N)
#define SPRITE_MOTION_N 32
#endif
#if !defined(SPRITE_MOTION_FIRST)
#define SPRITE_MOTION_FIRST 0
#endif
#if !defined(SPRITE_MOTION_OFFSET)
#define SPRITE_MOTION_OFFSET 0
#endif
#if !defined(SPRITE_MOTION_BOUNCE)
#define SPRITE_MOTION_BOUNCE 1
#endif
/* the fields (numbers: field f at table + f * N); positions are 4
   bytes, velocities 3, low byte first; UX and UY (2 bytes each) only
   with SPRITE_MOTION_WRAP_NOTES; WD and HT (the sprite's width and
   height less 1) only with SPRITE_MOTION_SIZED */
#if !defined(SPRITE_MOTION_F_FLAGS)
#define SPRITE_MOTION_F_FLAGS 0
#define SPRITE_MOTION_F_X     1
#define SPRITE_MOTION_F_Y     5
#define SPRITE_MOTION_F_VX    9
#define SPRITE_MOTION_F_VY    12
#define SPRITE_MOTION_F_UX    15
#define SPRITE_MOTION_F_UY    17
#if defined(SPRITE_MOTION_WRAP_NOTES)
#define SM_F_NEXT_ 19
#else
#define SM_F_NEXT_ 15
#endif
#define SPRITE_MOTION_F_WD    SM_F_NEXT_
#define SPRITE_MOTION_F_HT    (SM_F_NEXT_ + 1)
#if defined(SPRITE_MOTION_SIZED)
#define SPRITE_MOTION_FIELDS  (SM_F_NEXT_ + 2)
#else
#define SPRITE_MOTION_FIELDS  SM_F_NEXT_
#endif
#endif
/* the screen, 9 bytes: W, H, OX, OY (2 bytes each), the mode; at
   SPRITE_MOTION_GLOBALS (an address) if the program sets it, else
   after the fields */
#if !defined(SPRITE_MOTION_G_OFFSET)
#define SPRITE_MOTION_G_OFFSET (SPRITE_MOTION_FIELDS * SPRITE_MOTION_N)
#endif
#define SPRITE_MOTION_SIZE (SPRITE_MOTION_G_OFFSET + 9)

/* the edge modes (X16 Logo's WRAP, WINDOW, FENCE, as x16-kit/turtle's) */
#define SPRITE_MOTION_WRAP   0
#define SPRITE_MOTION_LIMIT  1
#define SPRITE_MOTION_STOP   2
#define SPRITE_MOTION_BOUNCE_MODE 3

/* the flags the kit uses; bits 2, 3, 4 and 6 are the program's */
#define SM_MOVING  0x01        /* the task moves it (it clears it at STOP, LIMIT) */
#define SM_SHOWN   0x02        /* the task places its sprite */
#define SM_STOPPED 0x20        /* an edge stopped it (STOP, LIMIT) */
#define SM_BOUNCED 0x80        /* it bounced (BOUNCE); the program clears it */

#if !defined(__ASSEMBLER__)
#include <stdbool.h>
#include <stdint.h>

/* the table cleared (nothing moving, the task off), the screen 320 x 240 from the top
   left, WRAP */
void sprite_motion_init(void);
/* the screen: W x H pixels, the origin's pixel (OX, OY), the edge mode */
void sprite_motion_screen(uint16_t w, uint16_t h, int16_t ox, int16_t oy, uint8_t mode);
/* slot i's position, 16.16 (SPRITE_MOTION_FIX(n) for whole n); its
   sprite placed there if shown */
void sprite_motion_place(uint8_t i, int32_t x, int32_t y);
/* where slot i is now (the task may be moving it) */
void sprite_motion_where(uint8_t i, int32_t *x, int32_t *y);
/* slot i's velocity, 8.16 a frame (kept to +-0x7FFFFF); zero stops it,
   anything else starts it (SM_STOPPED and SM_BOUNCED cleared) */
void sprite_motion_velocity(uint8_t i, int32_t vx, int32_t vy);
void sprite_motion_get_velocity(uint8_t i, int32_t *vx, int32_t *vy);
/* the pixels WRAP has moved slot i by since last asked (UX, UY;
   SPRITE_MOTION_WRAP_NOTES), and they start again from 0: a trail's
   line goes on to where it would be unwrapped, now + U */
void sprite_motion_notes(uint8_t i, int16_t *ux, int16_t *uy);
/* slot i's sprite's size in pixels (SPRITE_MOTION_SIZED) */
void sprite_motion_size(uint8_t i, uint8_t w, uint8_t h);
/* slot i's flags: those in clr cleared, then those in set set; the new
   flags (sprite_motion_flags(i, 0, 0) reads them) */
uint8_t sprite_motion_flags(uint8_t i, uint8_t clr, uint8_t set);
/* one frame of motion now (the task's work; X16: sprite_motion.S) */
void sprite_motion_frame(void);
/* the 60 Hz task, for the program's vs_tasks: a frame, while
   sprite_motion_on is nonzero (sprite_motion_velocity sets it) */
void sprite_motion_task(void);
extern volatile uint8_t sprite_motion_on;
#define SPRITE_MOTION_FIX(n) ((int32_t)(n) * 65536L)
#endif

#endif
