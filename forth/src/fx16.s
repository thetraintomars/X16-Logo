; fx16.s — FORTH.PRG's X16 words, from compiled code (lda #id / jsr
; f_x16): the dispatch into their banks by number (fsys.h's second set:
; sys_dispatch6 in SYS6_BANK below X8_FIRST, sys_dispatch8 in SYS8_BANK
; below X9_FIRST, sys_dispatch9 in SYS9_BANK below XS_FIRST,
; sys_dispatch16 in SYS16_BANK below X11_FIRST, sys_dispatch11 in
; SYS11_BANK from it), X saved in f_dsp while the C runs, and the
; caller's bank and X back after. The program's, not the core's (phase
; 4, 2026-12-29: from resident.s; X16 Logo has its own); fmain.c's
; forth_x16_word is the same for the interpreter.

RAM_BANK = $00

        .include "forth.inc"

        .section .text.forth_x16,"ax",@progbits
        .globl f_x16
f_x16:  stx mos8(f_dsp)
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
