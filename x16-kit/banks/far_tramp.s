; far_tramp.s — the shared FAR trampoline behind banks.h's FAR_STUB.
; Part of x16-kit (MIT licence; see README.md).
;
; A FAR_STUB is 6 bytes of resident code:
;
;     name:   jsr far_tramp
;             .byte BANK
;             .short target-1
;
; far_tramp reads the bank and target from the bytes after the stub's
; jsr, maps the bank, calls the target with A, X and the imaginary
; registers just as the caller left them, and maps the caller's bank
; back before returning to the stub's caller. That costs about 60
; cycles more than a FAR wrapper written in C, for 6 resident bytes a
; stub instead of about 22: use it for entry points that aren't called
; often.
;
; llvm-mos calling convention: arguments arrive in A, X and
; __rc2-__rc15 (more on the soft stack, which isn't touched here);
; results come back in A, X and __rc2 up. __rc16-__rc19 and Y may be
; clobbered by any call, and are used here only before the target runs
; and after it returns, so a call from inside the target, or an
; interrupt, can't disturb them.
;
; The caller's bank is kept on the hardware stack, under the address
; of far_back, so the target may itself call through stubs.

RAM_BANK = $00

        .section .text.far_tramp,"ax",@progbits
        .globl far_tramp
far_tramp:
        sta mos8(__rc16)        ; the arguments in A and X, for later
        stx mos8(__rc17)
        pla                     ; the stub's return address: the last
        sta mos8(__rc18)        ; byte of its jsr, so the bank is at
        pla                     ; +1 and the target at +2
        sta mos8(__rc19)
        lda RAM_BANK            ; the caller's bank, for far_back
        pha
        lda #>(far_back-1)      ; the target returns to far_back
        pha
        lda #<(far_back-1)
        pha
        ldy #3
        lda (__rc18),y          ; target-1, high byte
        pha
        dey
        lda (__rc18),y          ; target-1, low byte
        pha
        dey
        lda (__rc18),y          ; the target's bank
        sta RAM_BANK
        lda mos8(__rc16)
        ldx mos8(__rc17)
        rts                     ; to the target
far_back:
        tay                     ; A is (part of) the result: keep it
        pla
        sta RAM_BANK            ; the caller's bank back
        tya
        rts                     ; to the stub's caller
        .size far_tramp, . - far_tramp
