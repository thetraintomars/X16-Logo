; lforth.s — X16 Logo's f_x16 for Forth's core (phase 4, step 3c): no
; X16 words yet, so compiled code that reaches one is an error.

        .include "forth.inc"

        .section .text.lforth_x16,"ax",@progbits
        .globl f_x16
f_x16:  stx mos8(f_dsp)
        lda #6                  ; ERR_UNDEF (forth.h)
        jmp f_abort
