; fx16.s — FORTH.PRG's X16 words, from compiled code (lda #id / jsr
; f_x16): the dispatch into their banks by number (fsys.h's second set:
; sys_dispatch6 in SYS6_BANK below X8_FIRST, sys_dispatch8 in SYS8_BANK
; below X9_FIRST, sys_dispatch9 in SYS9_BANK below XS_FIRST,
; sys_dispatch16 in SYS16_BANK below X11_FIRST, sys_dispatch11 in
; SYS11_BANK from it), X saved in f_dsp while the C runs, and the
; caller's bank and X back after. The program's, not the core's (phase
; 4, 2026-12-29: from resident.s; X16 Logo has its own); fmain.c's
; forth_x16_word is the same for the interpreter.
;
; SETPIXEL and PIXEL have a fast path here (2026-12-29: they cost about
; 110 us each through the C, most of a falling grain of sand's time):
; in x16-kit/gfx's 320x240 mode (gfx_m 0), SETXOR off (sys6.c xor_on 0)
; and, for SETPIXEL, a colour below 256, the pixel's VRAM byte is
; y * 320 + x (gfx_int.h gfx_lo_addr), set or read through VERA's port
; 0, off-screen pixels left alone (PIXEL gives 0 there), as gfx_plot
; and gfx_read do. Anything else goes the usual way (fx_slow), which
; also reports a bad colour.

RAM_BANK = $00

        .include "forth.inc"

VERA_ADDR_L = $9F20
VERA_ADDR_M = $9F21
VERA_ADDR_H = $9F22
VERA_DATA0  = $9F23
VERA_CTRL   = $9F25

        .section .text.forth_x16,"ax",@progbits
        .globl f_x16
f_x16:  cmp #X_SETPIXEL         ; the busiest two first: no C on the way
        bne 1f
        jmp fx_setpixel
1:      cmp #X_PIXEL
        bne fx_slow
        jmp fx_pixel
fx_slow:
        stx mos8(f_dsp)
        tay
        lda RAM_BANK
        pha
        tya
        bmi 3f                  ; X9_FIRST is 128
        cmp #X8_FIRST
        bcs 1f
        ldx #SYS6_BANK
        stx RAM_BANK
        jsr sys_dispatch6
        bra 2f
1:      ldx #SYS8_BANK
        stx RAM_BANK
        jsr sys_dispatch8
        bra 2f
3:      cmp #X11_FIRST
        bcs 4f
        cmp #XS_FIRST
        bcs 5f
        ldx #SYS9_BANK
        stx RAM_BANK
        jsr sys_dispatch9
        bra 2f
4:      ldx #SYS11_BANK
        stx RAM_BANK
        jsr sys_dispatch11
        bra 2f
5:      ldx #SYS16_BANK
        stx RAM_BANK
        jsr sys_dispatch16
        bra 2f
2:      pla
        sta RAM_BANK
        ldx mos8(f_dsp)
        rts

; the pixel's address: y (2,x for SETPIXEL, 0,x for PIXEL: Y says
; which) and x (the cell above it) into VERA's address, port 0, no
; step; carry set if the pixel is off the screen (x >= 320, y >= 240)
fx_seek:
        lda DS+1,x                 ; (with X moved so 0,x is y, 2,x is x)
        bne 9f                  ; y over 255
        lda DS+0,x
        cmp #240
        bcs 9f
        lda DS+3,x                 ; x: below 256, or 256-319
        beq 1f
        cmp #1
        bne 9f
        lda DS+2,x
        cmp #64
        bcs 9f
1:      stz VERA_CTRL           ; port 0 (as gfx_io.h vr_seek)
        lda DS+0,x                 ; y * 64's high byte (y >> 2), first:
        lsr a                   ;   the shifts would lose the carry
        lsr a                   ;   from the low byte's sum
        sta mos8(f_tmp)
        lda DS+0,x                 ; y * 64's low byte (y << 6) ...
        asl a
        asl a
        asl a
        asl a
        asl a
        asl a
        clc
        adc DS+2,x                 ; ... + x's low byte
        sta VERA_ADDR_L
        lda mos8(f_tmp)         ; the high byte + x's high + that carry
        adc DS+3,x                 ;   (at most 59 + 1 + 1: no carry out)
        adc DS+0,x                 ; + y * 256
        sta VERA_ADDR_M
        lda #0                  ; the carry is bit 16; step 0
        adc #0
        sta VERA_ADDR_H
        clc
        rts
9:      sec
        rts

; SETPIXEL ( x y colour -- )
fx_setpixel:
        lda gfx_m               ; 640x480, SETXOR, or a colour past 255:
        ora xor_on              ;   the usual way
        ora DS+1,x
        beq 1f
        lda #X_SETPIXEL
        jmp fx_slow
1:      inx                     ; 0,x y, 2,x x
        inx
        jsr fx_seek
        bcs 2f
        dex
        dex
        lda DS+0,x
        sta VERA_DATA0
        inx
        inx
2:      inx                     ; drop y and x
        inx
        inx
        inx
        rts

; PIXEL ( x y -- colour )
fx_pixel:
        lda gfx_m               ; 640x480: the usual way
        beq 1f
        lda #X_PIXEL
        jmp fx_slow
1:      jsr fx_seek
        lda #0
        bcs 2f                  ; off the screen: 0
        lda VERA_DATA0
2:      inx                     ; ( colour ) in x's cell
        inx
        sta DS+0,x
        stz DS+1,x
        rts
