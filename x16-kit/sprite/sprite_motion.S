/* sprite_motion.S — sprites that move by themselves: once a frame, each
   moving slot's position += velocity, the edges, its sprite placed (see
   sprite_motion.h for the model and the table). A 60 Hz task for
   x16-kit/vsync (sprite_motion_task), or one frame on a program's call
   (sprite_motion_frame, which X16 Logo's own task calls, with its WHEN
   checks after). Part of x16-kit (MIT licence; see README.md). From X16
   Logo's x16/motion.s, instruction for instruction where Logo's
   settings apply, so its turtles move as before at the same cost.

   Cost: ~20 cycles a frame per slot not moving, ~250 per moving one
   (32 moving: ~8,000 cycles, 6% of a frame).

   The program's settings (sprite_place.h): SPRITE_MOTION_TABLE (its
   address; the table must be mapped while the task runs: a table in a
   RAM bank wants the program's vs_tasks to map that bank first),
   SPRITE_MOTION_TEMP (12 bytes of scratch), SPRITE_MOTION_ON (the byte
   the task looks at), the fields and screen's places, FIRST, OFFSET,
   Y_UP, WRAP_NOTES, BOUNCE, the sections, and two hooks, assembler
   macros the program defines in its sprite_config.h (under
   __ASSEMBLER__), each with X the slot and SM_PX, SM_PY its pixel:
     sprite_motion_placed  (SPRITE_MOTION_PLACED set) just after its
                           sprite is placed (shown slots only);
     sprite_motion_moved   (SPRITE_MOTION_MOVED set) last, every moving
                           slot that moved (Logo: its trails).
   A hook keeps X; it may use A and Y, and may return (rts) itself.

   Registers: A, X and Y (sprite_motion_task saves Y; X16 Logo's task
   does too). Zero page isn't touched. VERA's port 0 address and CTRL
   are saved and put back (x16-kit/vsync vera_save). */
#include "sprite_motion.h"

#if !defined(SPRITE_MOTION_SECTION)
#define SPRITE_MOTION_SECTION .text.sprite_motion
#endif
#if !defined(SPRITE_MOTION_TASK_SECTION)
#define SPRITE_MOTION_TASK_SECTION .text.sprite_motion_task
#endif

VERA_ADDR_L = $9F20
VERA_ADDR_M = $9F21
VERA_ADDR_H = $9F22
VERA_DATA0  = $9F23
N           = SPRITE_MOTION_N

; ---- where things are --------------------------------------------------
#if !defined(SPRITE_MOTION_TABLE)
        .section .bss.sprite_motion_table,"aw",@nobits
        .globl sprite_motion_table
sprite_motion_table:
        .zero SPRITE_MOTION_SIZE
#define SPRITE_MOTION_TABLE sprite_motion_table
#endif
#if !defined(SPRITE_MOTION_TEMP)
        .section .bss.sprite_motion_temp,"aw",@nobits
sm_temp:
        .zero 12
#define SPRITE_MOTION_TEMP sm_temp
#endif
#if !defined(SPRITE_MOTION_ON)
        .section .bss.sprite_motion_on,"aw",@nobits
        .globl sprite_motion_on
sprite_motion_on:
        .zero 1
#define SPRITE_MOTION_ON sprite_motion_on
#endif

SM_T    = SPRITE_MOTION_TABLE
FLAGS   = SM_T + SPRITE_MOTION_F_FLAGS * N
X0      = SM_T + SPRITE_MOTION_F_X * N     ; x: 16.16, low byte first
Y0      = SM_T + SPRITE_MOTION_F_Y * N     ; y
VX0     = SM_T + SPRITE_MOTION_F_VX * N    ; velocity: 8.16 a frame
VY0     = SM_T + SPRITE_MOTION_F_VY * N
#if defined(SPRITE_MOTION_WRAP_NOTES)
UXL     = SM_T + SPRITE_MOTION_F_UX * N    ; pixels wrapped by since the
UXH     = UXL + N                          ;   program took them
UYL     = SM_T + SPRITE_MOTION_F_UY * N
UYH     = UYL + N
#endif
#if defined(SPRITE_MOTION_GLOBALS)
G       = SPRITE_MOTION_GLOBALS
#else
G       = SM_T + SPRITE_MOTION_G_OFFSET
#endif
G_W     = G + 0                 ; [2] the screen: width, height
G_H     = G + 2
G_OX    = G + 4                 ; [2] the pixel of the origin
G_OY    = G + 6
G_MODE  = G + 8                 ; SPRITE_MOTION_WRAP ... (sprite_motion.h)
NX      = SPRITE_MOTION_TEMP + 0   ; [4] the new x, before it is kept
NY      = SPRITE_MOTION_TEMP + 4   ; [4] the new y
SM_PX   = SPRITE_MOTION_TEMP + 8   ; [2] its pixel column (for the hooks)
SM_PY   = SPRITE_MOTION_TEMP + 10  ; [2] its pixel row
/* slot 0's attribute bytes 2-5 (x, y) */
SPR_XY  = $FC00 + 8 * SPRITE_MOTION_FIRST + 2

; ---- the task ------------------------------------------------------------

        .section SPRITE_MOTION_TASK_SECTION,"ax",@progbits
; void sprite_motion_task(void): from the vs_tasks of the program.
        .globl sprite_motion_task
sprite_motion_task:
        lda SPRITE_MOTION_ON
        beq 9f
        phy
        jsr sprite_motion_frame
        ply
9:      rts

        .section SPRITE_MOTION_SECTION,"ax",@progbits
; void sprite_motion_frame(void): every moving slot one frame on.
        .globl sprite_motion_frame
sprite_motion_frame:
        jsr vera_save           ; sprites are written through VERA port 0
        ldx #N - 1              ; every slot, the last first
2:      lda FLAGS,x
        lsr                     ; SM_MOVING into carry
        bcc 3f
        jsr move_one
3:      dex
        bpl 2b
        jmp vera_restore

; move_one: slot X one frame on. Keeps X; uses A and Y.
move_one:
        ; ---- 1. NX, NY = position + velocity (32-bit + 24-bit signed) ----
        clc
        lda X0,x
        adc VX0,x
        sta NX
        lda X0+N,x
        adc VX0+N,x
        sta NX+1
        lda X0+2*N,x
        adc VX0+2*N,x
        sta NX+2
        ldy #0                  ; the top byte of the velocity, sign-extended
        lda VX0+2*N,x           ; (ldy, lda, dey, tya leave carry alone)
        bpl 1f
        dey
1:      tya
        adc X0+3*N,x
        sta NX+3
        clc
        lda Y0,x
        adc VY0,x
        sta NY
        lda Y0+N,x
        adc VY0+N,x
        sta NY+1
        lda Y0+2*N,x
        adc VY0+2*N,x
        sta NY+2
        ldy #0
        lda VY0+2*N,x
        bpl 1f
        dey
1:      tya
        adc Y0+3*N,x
        sta NY+3
        jsr pixels              ; SM_PX, SM_PY from NX, NY

        ; ---- 2. the edges ----
        lda G_MODE
        beq wrap                ; WRAP
        cmp #SPRITE_MOTION_STOP
        beq fence
#if SPRITE_MOTION_BOUNCE
        cmp #SPRITE_MOTION_BOUNCE_MODE
        bne 1f
        jmp bounce
1:
#endif
        ; LIMIT: anywhere up to +-8191 whole units: the top byte of the whole
        ; part, + $20, must be within $00-$3F
        lda NX+3
        clc
        adc #$20
        and #$C0
        bne stop
        lda NY+3
        clc
        adc #$20
        and #$C0
        bne stop
        jmp keep
fence:  ; STOP: the pixel must stay on the screen, else it stops here
        lda SM_PX+1
        bmi stop                ; left of the screen
        lda SM_PX
        cmp G_W
        lda SM_PX+1
        sbc G_W+1
        bcs stop                ; PX >= width
        lda SM_PY+1
        bmi stop                ; above
        lda SM_PY
        cmp G_H
        lda SM_PY+1
        sbc G_H+1
        bcs stop                ; PY >= height
        jmp keep
stop:   ; stopped where it was: not moving any more, and the program can
        ; tell why
        lda FLAGS,x
        and #$FF ^ SM_MOVING    ; not moving ...
        ora #SM_STOPPED         ; ... because an edge stopped it
        sta FLAGS,x
        rts
wrap:   ; WRAP: off one side, on at the other (one wrap a frame at most:
        ; 127 a frame is less than a screen). U notes the jump, so a
        ; trail can go on past the edge (unwrapped = now + U).
        lda SM_PX+1
        bpl 1f
        jsr x_plus_w            ; off the left: x += width
        bra 2f
1:      lda SM_PX
        cmp G_W
        lda SM_PX+1
        sbc G_W+1
        bcc 2f
        jsr x_minus_w           ; off the right: x -= width
2:      lda SM_PY+1
        bpl 3f
        jsr y_top               ; above the top: on at the bottom
        bra keep
3:      lda SM_PY
        cmp G_H
        lda SM_PY+1
        sbc G_H+1
        bcc keep
        jsr y_bottom            ; below the bottom: on at the top

keep:   ; ---- the new position stays ----
        lda NX
        sta X0,x
        lda NX+1
        sta X0+N,x
        lda NX+2
        sta X0+2*N,x
        lda NX+3
        sta X0+3*N,x
        lda NY
        sta Y0,x
        lda NY+1
        sta Y0+N,x
        lda NY+2
        sta Y0+2*N,x
        lda NY+3
        sta Y0+3*N,x

        ; ---- 3. the sprite: attribute bytes 2-5 of sprite FIRST + i, at
        ; VRAM $1FC00 + 8 * (FIRST + i) + 2 (N <= 32: 8i fits a byte) ----
        lda FLAGS,x
        and #SM_SHOWN
        beq 4f
        txa
        asl
        asl
        asl
        clc
        adc #<SPR_XY
        sta VERA_ADDR_L
        lda #>SPR_XY
        adc #0
        sta VERA_ADDR_M
        lda #$11                ; VRAM bit 16; increment 1
        sta VERA_ADDR_H
#if SPRITE_MOTION_OFFSET
        sec                     ; the top left of the sprite: the pixel less
        lda SM_PX               ; the offset, 10 bits
        sbc #SPRITE_MOTION_OFFSET
        sta VERA_DATA0
        lda SM_PX+1
        sbc #0
        and #3
        sta VERA_DATA0
        sec
        lda SM_PY
        sbc #SPRITE_MOTION_OFFSET
        sta VERA_DATA0
        lda SM_PY+1
        sbc #0
        and #3
        sta VERA_DATA0
#else
        lda SM_PX               ; the top left of the sprite: the pixel
        sta VERA_DATA0
        lda SM_PX+1
        and #3
        sta VERA_DATA0
        lda SM_PY
        sta VERA_DATA0
        lda SM_PY+1
        and #3
        sta VERA_DATA0
#endif
#if defined(SPRITE_MOTION_PLACED)
        sprite_motion_placed
#endif
4:
#if defined(SPRITE_MOTION_MOVED)
        sprite_motion_moved
#endif
        rts

; SM_PX = round(NX) + OX; SM_PY = round(NY) + OY, or OY - round(NY) with
; y up. Rounding: the top bit of the fraction, by carry (cmp #$80 sets it
; when >= $80).
pixels:
        lda NX+1
        cmp #$80
        lda NX+2
        adc G_OX
        sta SM_PX
        lda NX+3
        adc G_OX+1
        sta SM_PX+1
#if defined(SPRITE_MOTION_Y_UP)
        lda NY+1                ; R = round(NY) into PY first ...
        cmp #$80
        lda NY+2
        adc #0
        sta SM_PY
        lda NY+3
        adc #0
        sta SM_PY+1
        sec                     ; ... then PY = OY - R
        lda G_OY
        sbc SM_PY
        sta SM_PY
        lda G_OY+1
        sbc SM_PY+1
        sta SM_PY+1
#else
        lda NY+1
        cmp #$80
        lda NY+2
        adc G_OY
        sta SM_PY
        lda NY+3
        adc G_OY+1
        sta SM_PY+1
#endif
        rts

; The wraps: the whole part of NX or NY (bytes 2-3) and the pixel move
; by a screen width or height, and U by the opposite of the move of the pixel
; (the pixel moves by +-k: U -= k, so now + U is where it would be).
; whole_add, whole_sub: the whole part of n (bytes 2-3) plus or minus a
.macro whole_add n, a
        clc
        lda \n+2
        adc \a
        sta \n+2
        lda \n+3
        adc \a+1
        sta \n+3
.endm
.macro whole_sub n, a
        sec
        lda \n+2
        sbc \a
        sta \n+2
        lda \n+3
        sbc \a+1
        sta \n+3
.endm
.macro add16 p, a
        clc
        lda \p
        adc \a
        sta \p
        lda \p+1
        adc \a+1
        sta \p+1
.endm
.macro sub16 p, a
        sec
        lda \p
        sbc \a
        sta \p
        lda \p+1
        sbc \a+1
        sta \p+1
.endm
.macro add16x lo, hi, a         ; 16-bit field of slot X (lo,x hi,x) += a
        clc
        lda \lo,x
        adc \a
        sta \lo,x
        lda \hi,x
        adc \a+1
        sta \hi,x
.endm
.macro sub16x lo, hi, a
        sec
        lda \lo,x
        sbc \a
        sta \lo,x
        lda \hi,x
        sbc \a+1
        sta \hi,x
.endm

x_plus_w:                       ; x += W; PX += W; U -= W
        whole_add NX, G_W
        add16 SM_PX, G_W
#if defined(SPRITE_MOTION_WRAP_NOTES)
        sub16x UXL, UXH, G_W
#endif
        rts
x_minus_w:                      ; x -= W; PX -= W; U += W
        whole_sub NX, G_W
        sub16 SM_PX, G_W
#if defined(SPRITE_MOTION_WRAP_NOTES)
        add16x UXL, UXH, G_W
#endif
        rts
y_top:                          ; above the top: PY += H; U -= H
#if defined(SPRITE_MOTION_Y_UP)
        whole_sub NY, G_H       ; y up the screen: y -= H
#else
        whole_add NY, G_H
#endif
        add16 SM_PY, G_H
#if defined(SPRITE_MOTION_WRAP_NOTES)
        sub16x UYL, UYH, G_H
#endif
        rts
y_bottom:                       ; below the bottom: PY -= H; U += H
#if defined(SPRITE_MOTION_Y_UP)
        whole_add NY, G_H
#else
        whole_sub NY, G_H
#endif
        sub16 SM_PY, G_H
#if defined(SPRITE_MOTION_WRAP_NOTES)
        add16x UYL, UYH, G_H
#endif
        rts

#if SPRITE_MOTION_BOUNCE
; BOUNCE: off an edge and still heading out, the velocity that way turns
; round and that coordinate stays where it was (heading back in already:
; it goes on). SM_BOUNCED set; then the pixel again, and kept.
.macro neg24 v                  ; velocity of slot X at v = -v
        sec
        lda #0
        sbc \v,x
        sta \v,x
        lda #0
        sbc \v+N,x
        sta \v+N,x
        lda #0
        sbc \v+2*N,x
        sta \v+2*N,x
.endm
bounce:
        lda SM_PX+1
        bmi 1f                  ; off the left
        lda SM_PX
        cmp G_W
        lda SM_PX+1
        sbc G_W+1
        bcc 3f                  ; on the screen across
        lda VX0+2*N,x           ; off the right: heading right (VX >= 0)?
        bmi 3f
        bra 2f
1:      lda VX0+2*N,x           ; off the left: heading left (VX < 0)?
        bpl 3f
2:      neg24 VX0
        lda X0,x                ; x stays
        sta NX
        lda X0+N,x
        sta NX+1
        lda X0+2*N,x
        sta NX+2
        lda X0+3*N,x
        sta NX+3
        lda FLAGS,x
        ora #SM_BOUNCED
        sta FLAGS,x
3:      lda SM_PY+1
        bmi 4f                  ; above the top
        lda SM_PY
        cmp G_H
        lda SM_PY+1
        sbc G_H+1
        bcc 6f                  ; on the screen down
        lda VY0+2*N,x           ; below the bottom: heading down?
#if defined(SPRITE_MOTION_Y_UP)
        bpl 6f                  ;   (y up: down is VY < 0)
#else
        bmi 6f                  ;   (down is VY >= 0)
#endif
        bra 5f
4:      lda VY0+2*N,x           ; above the top: heading up?
#if defined(SPRITE_MOTION_Y_UP)
        bmi 6f                  ;   (up is VY >= 0)
#else
        bpl 6f                  ;   (up is VY < 0)
#endif
5:      neg24 VY0
        lda Y0,x                ; y stays
        sta NY
        lda Y0+N,x
        sta NY+1
        lda Y0+2*N,x
        sta NY+2
        lda Y0+3*N,x
        sta NY+3
        lda FLAGS,x
        ora #SM_BOUNCED
        sta FLAGS,x
6:      jsr pixels
        jmp keep
#endif
