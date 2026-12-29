/* sprite_config.h — X16 Logo's settings for x16-kit/sprite (read by its
   sprite_place.h). Only the motion task's: Logo's turtles that move by
   themselves (services/motion.h) are x16-kit/sprite's motion
   (sprite_motion.S), over Logo's table in RAM bank 5, with Logo's own
   fields between the kit's, and Logo's trails and WHEN [touching]
   notes as the hooks. The rest of the table, motion_task's gate and
   WHEN's checks stay in x16/motion.s. Read by the assembler too: only
   #defines, the hooks' macros under __ASSEMBLER__. */
#ifndef LOGO_SPRITE_CONFIG_H
#define LOGO_SPRITE_CONFIG_H

/* slot i is turtle i + 1's sprite, centred on its pixel (16x16), y up
   the screen, with the wraps noted for the trails; no BOUNCE (Logo has
   WRAP, WINDOW and FENCE: the kit's WRAP, LIMIT and STOP) */
#define SPRITE_MOTION_N 32
#define SPRITE_MOTION_FIRST 1
#define SPRITE_MOTION_OFFSET 8
#define SPRITE_MOTION_Y_UP 1
#define SPRITE_MOTION_WRAP_NOTES 1
#define SPRITE_MOTION_BOUNCE 0
/* services/motion.h's fields MT_FLAGS, MT_X0, MT_Y0, MT_UXL, MT_UYL,
   MT_VX0, MT_VY0; the screen at MT_G + G_WL (W, H, half of each as the
   origin, the edge mode: Logo's G_WL .. G_MODE) */
#define SPRITE_MOTION_F_FLAGS 0
#define SPRITE_MOTION_F_X 1
#define SPRITE_MOTION_F_Y 5
#define SPRITE_MOTION_F_UX 9
#define SPRITE_MOTION_F_UY 11
#define SPRITE_MOTION_F_VX 14
#define SPRITE_MOTION_F_VY 17
#define SPRITE_MOTION_FIELDS 39
#define SPRITE_MOTION_G_OFFSET (44 * 32 + 2)

#if defined(__ASSEMBLER__)
/* the table at $A000 in bank 5 (vs_tasks maps it for motion_task);
   golden RAM (core/memmap.h): mt_on, and the task's 12 bytes */
#define SPRITE_MOTION_TABLE 0xA000
#define SPRITE_MOTION_ON 0x047D
#define SPRITE_MOTION_TEMP 0x0481
#define SPRITE_MOTION_SECTION .bank5.text.motion_kit
#define SPRITE_MOTION_TASK_SECTION .bank5.text.motion_kit_task /* unused */

/* the hooks (sprite_motion.S says when; X the turtle index, SM_PX and
   SM_PY its pixel). Addresses as services/motion.h's. */
LOGO_MT      = 0xA000
LOGO_MF_PEN  = 0x04
LOGO_MF_DOTS = 0x08
LOGO_PEND    = LOGO_MT + 13*32  /* 1: a line trail is due */
LOGO_DOTN    = LOGO_MT + 20*32  /* dots every DOTN frames */
LOGO_DOTC    = LOGO_MT + 21*32  /*   frames since the last */
LOGO_RB_N    = LOGO_MT + 39*32  /* the dot ring: turtle number */
LOGO_RB_XL   = LOGO_MT + 40*32  /*   pixel x, y */
LOGO_RB_XH   = LOGO_MT + 41*32
LOGO_RB_YL   = LOGO_MT + 42*32
LOGO_RB_YH   = LOGO_MT + 43*32
LOGO_G_HEAD  = LOGO_MT + 44*32  /* the head of the ring (ours), tail (C) */
LOGO_G_TAIL  = LOGO_G_HEAD + 1
LOGO_SP_XL   = LOGO_MT + 48*32  /* each sprite centre, for WHEN [touching] */
LOGO_SP_XH   = LOGO_MT + 49*32
LOGO_SP_YL   = LOGO_MT + 50*32
LOGO_SP_YH   = LOGO_MT + 51*32
LOGO_MT_ANY  = 0x047E           /* 1: a trail is due (C draws, clears it) */
LOGO_RING_MASK = 31

/* placed: where it is, for WHEN [touching] */
#define SPRITE_MOTION_PLACED 1
.macro sprite_motion_placed
        lda SM_PX
        sta LOGO_SP_XL,x
        lda SM_PX+1
        sta LOGO_SP_XH,x
        lda SM_PY
        sta LOGO_SP_YL,x
        lda SM_PY+1
        sta LOGO_SP_YH,x
.endm

/* moved: the trail, with the pen down; a line due (C draws it from
   where it was last drawn), or every DOTN frames a dot into the ring
   (full: the dot is dropped, a gap) */
#define SPRITE_MOTION_MOVED 1
.macro sprite_motion_moved
        lda FLAGS,x
        and #LOGO_MF_PEN
        beq 9f                  /* pen up: none */
        lda FLAGS,x
        and #LOGO_MF_DOTS
        bne 5f
        lda #1                  /* a line: due */
        sta LOGO_PEND,x
        sta LOGO_MT_ANY
9:      rts
5:      inc LOGO_DOTC,x         /* a dot every DOTN frames */
        lda LOGO_DOTC,x
        cmp LOGO_DOTN,x
        bcc 9b
        stz LOGO_DOTC,x
        ldy LOGO_G_HEAD         /* room in the ring? head + 1 == tail: full */
        tya
        inc a
        and #LOGO_RING_MASK
        cmp LOGO_G_TAIL
        beq 9b
        pha                     /* the new head, kept until the entry is in */
        txa
        inc a                   /* turtle number = i + 1 */
        sta LOGO_RB_N,y
        lda SM_PX
        sta LOGO_RB_XL,y
        lda SM_PX+1
        sta LOGO_RB_XH,y
        lda SM_PY
        sta LOGO_RB_YL,y
        lda SM_PY+1
        sta LOGO_RB_YH,y
        pla
        sta LOGO_G_HEAD         /* last: C reads up to the head */
        lda #1
        sta LOGO_MT_ANY
.endm

#elif !defined(__mos__)
/* the PC: the table where the host's bank 5 is mapped (motion_tick maps
   it), and the hooks as C (services/motion_res.c) */
#include <stdbool.h>
#include <stdint.h>
extern uint8_t *hal_host_window;
#define SPRITE_MOTION_TABLE (hal_host_window)
void logo_motion_placed(uint8_t i, int16_t px, int16_t py);
void logo_motion_moved(uint8_t i, int16_t px, int16_t py);
void spr_move(uint8_t n, int16_t x, int16_t y);
#define SPRITE_MOTION_PUT_C(n, px, py) spr_move((n), (px), (py))   /* centred */
#define SPRITE_MOTION_PLACED_C(i, px, py) logo_motion_placed((i), (px), (py))
#define SPRITE_MOTION_MOVED_C(i, px, py) logo_motion_moved((i), (px), (py))
#endif

#endif
