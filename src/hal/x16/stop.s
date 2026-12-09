; stop.s — the KERNAL's STOP key test, which the llvm-mos SDK doesn't wrap.
;
; KERNAL STOP ($FFE1) reports whether the STOP key (Ctrl+C or
; Pause/Break on the X16) has been pressed, from the flag the keyboard
; driver sets in the 60 Hz interrupt; it returns with Z set if so. C can't
; read the Z flag, so this turns it into a bool.

        .section .text.kernal_stop,"ax",@progbits
        .globl kernal_stop
; bool kernal_stop(void): 1 if STOP is pressed, else 0 (in A)
kernal_stop:
        jsr $FFE1               ; KERNAL STOP: Z = 1 if pressed
        beq 1f                  ; pressed (lda below would change Z)
        lda #0                  ; not pressed
        rts
1:      lda #1                  ; pressed
        rts
