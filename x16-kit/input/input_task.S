/* input_task.S — sampling the mouse: a 60 Hz task (x16-kit/vsync, whose
   rules it keeps), for input.c's mouse_read. Part of x16-kit (MIT
   licence; see README.md). From X16 Logos x16/mouseirq.s. Settings:
   input_place.h (INPUT_TASK_SECTION, INPUT_STATE, INPUT_CLICKS).

   Why in the interrupt: a program looks at the mouse only now and then;
   a quick press between two looks would be lost. Sampled every frame,
   the last press (which button, and where) is kept until mouse_read
   takes it. It does nothing until mouse_on sets ms_on.

   Uses A and X; saves Y and the zero page it borrows. */
#include "input_place.h"
#if !defined(INPUT_TASK_SECTION)
#define INPUT_TASK_SECTION .text.input_task
#endif

MOUSE_GET = $FF6B               ; KERNAL: X = zero-page address for x, y
R0        = $02                 ; KERNAL r0-r1, where MOUSE_GET puts them

        .globl ms_on, ms_x, ms_y, ms_b, ms_click, ms_cx, ms_cy, ms_clicks
#if defined(INPUT_STATE)
ms_on     = INPUT_STATE         ; 1: sample the mouse each VSYNC
ms_x      = INPUT_STATE + 1     ; [2] position in pixels
ms_y      = INPUT_STATE + 3     ; [2]
ms_b      = INPUT_STATE + 5     ; buttons held
ms_prev   = INPUT_STATE + 6     ; buttons held at the last VSYNC
ms_click  = INPUT_STATE + 7     ; last press: 1 left, 2 right, 3 middle
ms_cx     = INPUT_STATE + 8     ; [2] where it was
ms_cy     = INPUT_STATE + 10    ; [2]
#else
        .section .bss.input_state,"aw",@nobits
ms_on:    .zero 1
ms_x:     .zero 2
ms_y:     .zero 2
ms_b:     .zero 1
ms_prev:  .zero 1
ms_click: .zero 1
ms_cx:    .zero 2
ms_cy:    .zero 2
#endif
#if defined(INPUT_CLICKS)
ms_clicks = INPUT_CLICKS        ; presses so far
#else
        .section .bss.input_clicks,"aw",@nobits
ms_clicks: .zero 1
#endif

        .section INPUT_TASK_SECTION,"ax",@progbits

; mouse_task_reset: no press remembered (vs_install, interrupts off).
        .globl mouse_task_reset
mouse_task_reset:
        stz ms_prev
        stz ms_click
        rts

; mouse_task: one frame. Position and buttons into ms_x/ms_y/ms_b, and a
; new press (a button down now that wasnt last time) into ms_click with
; its position. MOUSE_GET writes x and y to zero page r0-r1 ($02-$05),
; which the interrupted program may be using, so they are saved on the
; stack and put back. (The KERNALs own interrupt code does the same
; around its MOUSE_GET. It sets the interrupt flag and maps RAM bank 0
; while it runs, then puts our bank back.)
        .globl mouse_task
mouse_task:
        lda ms_on
        bne 0f
        rts                     ; off until mouse_on
0:      phy
        ldy #3
1:      lda R0,y                ; save r0-r1
        pha
        dey
        bpl 1b
        ldx #R0
        jsr MOUSE_GET           ; A = buttons (X = wheel, unused)
        and #7                  ; left, right, middle
        sta ms_b
        lda R0                  ; position
        sta ms_x
        lda R0+1
        sta ms_x+1
        lda R0+2
        sta ms_y
        lda R0+3
        sta ms_y+1
        ldy #0
2:      pla                     ; r0-r1 back
        sta R0,y
        iny
        cpy #4
        bne 2b
        lda ms_prev             ; pressed since last time?
        eor #$FF
        and ms_b
        beq 5f
        ldx #1                  ; which: left (bit 0) first, then right,
3:      lsr                     ; then middle
        bcs 4f
        inx
        bra 3b
4:      stx ms_click
        inc ms_clicks           ; one more press (for the program)
        lda ms_x                ; and where
        sta ms_cx
        lda ms_x+1
        sta ms_cx+1
        lda ms_y
        sta ms_cy
        lda ms_y+1
        sta ms_cy+1
5:      lda ms_b
        sta ms_prev
        ply
        rts
