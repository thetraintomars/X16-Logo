; lforth.s — X16 Logo's f_x16 for Forth's core (phase 4): the X16 words
; from compiled code (lda #id / jsr f_x16, the caller's code bank
; mapped, X the data stack). SETPIXEL and PIXEL jump to their fast
; paths in the kernel (kernel.s lk_setpixel, lk_pixel: every code bank
; holds the kernel, so they cost no resident RAM); those and the rest go
; the usual way through lfx_slow: lforth.c's forth_x16_word, a stub into
; bank 31 (lforth31.c lf_x16_b), with X saved in f_dsp while the C
; runs, and the caller's bank and X back after. Resident.

RAM_BANK = $00

        .include "forth.inc"

        .section .text.lforth_x16,"ax",@progbits
        .globl f_x16, lfx_slow
f_x16:  cmp #X_SETPIXEL         ; the busiest two first: no C on the way
        bne 1f
        jmp lk_setpixel
1:      cmp #X_PIXEL
        bne lfx_slow
        jmp lk_pixel
lfx_slow:                       ; A = the word's number
        stx mos8(f_dsp)
        tay
        lda RAM_BANK
        pha
        tya
        jsr forth_x16_word
        pla
        sta RAM_BANK
        ldx mos8(f_dsp)
        rts
