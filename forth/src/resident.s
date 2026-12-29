; resident.s — the Forth prototype's resident machinery: zero page,
; the loop stack, error frames, calls between code banks, and access
; to the data bank. Everything that switches RAM_BANK is here, in
; ordinary RAM, never in a bank.

RAM_BANK = $00

        .include "forth.inc"

; ---- zero page ---------------------------------------------------------
; The data stack: 8 bytes spare below (so a loop body that pushes a
; few cells too many is caught at its back edge before it reaches
; anything else), 56 bytes (28 cells) in use, 8 spare above for
; underflow.
        .section .zp.bss,"aw",@nobits
        .globl f_stack, f_dsp, f_lsp, f_tmp, f_fp
f_stack: .zero 72
f_dsp:  .zero 1         ; X, while C code runs
f_lsp:  .zero 1         ; the loop stack's top level (0: none)
f_tmp:  .zero 6         ; scratch for the primitives
f_fp:   .zero 2         ; the far call's inline bytes

; ---- ordinary RAM -------------------------------------------------------
        .section .bss.forth,"aw",@nobits
        .globl lp_clo, lp_chi, lp_flo, lp_fhi, f_err, f_w
f_w:    .zero 2         ; the address a call jumps to
lp_clo: .zero LOOP_MAX+1
lp_chi: .zero LOOP_MAX+1
lp_flo: .zero LOOP_MAX+1
lp_fhi: .zero LOOP_MAX+1
f_err:  .zero 1         ; the error being unwound (0: none)
        .globl f_throw
f_throw: .zero 2        ; with ERR_THROW: the number THROW was given
f_t:    .zero 1
f_tmpx: .zero 1
f_savb: .zero 1
f_sav_s: .zero 1        ; the innermost frame: the 6502 stack pointer
f_sav_sp: .zero 2       ; and the C soft stack pointer

        .section .text.forth_res,"ax",@progbits

; ---- frames ------------------------------------------------------------
; uint8_t forth_execute(uint16_t xt): runs a Forth word from C. Returns
; 0, or the error that stopped it. Saves the frame f_abort unwinds to.
        .globl forth_execute
forth_execute:
        sta f_w
        stx f_w+1
        jsr fr_push
        jsr r_xt_decode
        ldx mos8(f_dsp)
        jsr fr_jump
        stx mos8(f_dsp)
        lda #0
        jmp fr_pop

; uint8_t f_guard(void (*fn)(void)): calls a C function in the system
; bank under a frame, so it can stop with f_abort. Returns 0 or the
; error.
        .globl f_guard
f_guard:
        lda mos8(__rc2)         ; a pointer comes in __rc2/__rc3
        sta f_w
        lda mos8(__rc3)
        sta f_w+1
        jsr fr_push
        lda #SYS_BANK
        sta RAM_BANK
        jsr fr_jump
        lda #0
        jmp fr_pop

; fr_push saves the caller's bank and the outer frame on the 6502 stack
; under its own return address, and makes this the innermost frame.
fr_push:
        pla                     ; our return address, to put back on top
        sta mos8(f_fp)
        pla
        sta mos8(f_fp+1)
        lda RAM_BANK
        pha
        lda f_sav_s
        pha
        lda f_sav_sp
        pha
        lda f_sav_sp+1
        pha
        sec                     ; 12 bytes of the C soft stack keep the
        lda mos8(__rc0)         ; caller's callee-saved registers, which
        sbc #12                 ; f_abort puts back: code it cuts short
        sta mos8(__rc0)         ; never restores them itself
        sta f_sav_sp
        lda mos8(__rc1)
        sbc #0
        sta mos8(__rc1)
        sta f_sav_sp+1
        ldy #9
1:      lda __rc20,y            ; __rc20-__rc29 are $0E-$17
        sta (mos8(__rc0)),y
        dey
        bpl 1b
        ldy #10
        lda mos8(__rc30)
        sta (mos8(__rc0)),y
        iny
        lda mos8(__rc31)
        sta (mos8(__rc0)),y
        tsx
        stx f_sav_s
        lda mos8(f_fp+1)
        pha
        lda mos8(f_fp)
        pha
        rts

; fr_pop: A = the result. Restores the outer frame and the caller's
; bank, and returns to forth_execute's or f_guard's caller.
fr_pop:
        tay
        clc                     ; give back fr_push's 12 bytes
        lda mos8(__rc0)
        adc #12
        sta mos8(__rc0)
        lda mos8(__rc1)
        adc #0
        sta mos8(__rc1)
        pla
        sta f_sav_sp+1
        pla
        sta f_sav_sp
        pla
        sta f_sav_s
        pla
        sta RAM_BANK
        tya
        ldx #0
        rts

fr_jump:
        jmp (f_w)

; f_abort: A = error. Unwinds to the innermost frame, which returns the
; error to its C caller. void f_abort(uint8_t) from C, never returns.
        .globl f_abort, f_abort_again
f_abort:
        sta f_err
f_abort_again:
        ldx f_sav_s
        txs
        lda f_sav_sp
        sta mos8(__rc0)
        lda f_sav_sp+1
        sta mos8(__rc1)
        ldy #9
1:      lda (mos8(__rc0)),y
        sta __rc20,y
        dey
        bpl 1b
        ldy #10
        lda (mos8(__rc0)),y
        sta mos8(__rc30)
        iny
        lda (mos8(__rc0)),y
        sta mos8(__rc31)
        lda f_err
        jmp fr_pop

; ---- calling C from Forth ----------------------------------------------
; Compiled code: lda #id / jsr f_sys. Runs sys_dispatch(id) in bank
; SYS_BANK, for an id from S4_FIRST sys_dispatch4(id) in SYS4_BANK, for
; one from 128 sys_dispatch3(id) in SYS3_BANK, from S5_FIRST
; sys_dispatch5(id) in SYS5_BANK, or for one from S2_FIRST to 63
; sys_dispatch2(id) in SYS2_BANK, with X saved in f_dsp.
        .globl f_sys
f_sys:  stx mos8(f_dsp)
        tay
        lda RAM_BANK
        pha
        tya
        bmi 1f
        cmp #S4_FIRST
        bcs 3f
        cmp #S2_FIRST
        bcs 5f
        ldx #SYS_BANK
        stx RAM_BANK
        jsr sys_dispatch
        bra 2f
3:      ldx #SYS4_BANK
        stx RAM_BANK
        jsr sys_dispatch4
        bra 2f
1:      cmp #S5_FIRST
        bcs 4f
        ldx #SYS3_BANK
        stx RAM_BANK
        jsr sys_dispatch3
        bra 2f
4:      ldx #SYS5_BANK
        stx RAM_BANK
        jsr sys_dispatch5
        bra 2f
5:      ldx #SYS2_BANK
        stx RAM_BANK
        jsr sys_dispatch2
2:      pla
        sta RAM_BANK
        ldx mos8(f_dsp)
        rts

; Compiled code: lda #id / jsr f_x16, for the X16's own words (fsys.h's
; second set of numbers): sys_dispatch6(id) in SYS6_BANK below X8_FIRST,
; sys_dispatch8(id) in SYS8_BANK below X9_FIRST, sys_dispatch9(id) in
; SYS9_BANK below X13_FIRST, sys_dispatch13(id) in SYS13_BANK below
; X11_FIRST, sys_dispatch11(id) in SYS11_BANK from it,
; with X saved in f_dsp.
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
        bra 2b
1:      ldx #SYS8_BANK
        stx RAM_BANK
        jsr sys_dispatch8
        bra 2b
3:      cmp #X11_FIRST
        bcs 4f
        cmp #X13_FIRST
        bcs 5f
        ldx #SYS9_BANK
        stx RAM_BANK
        jsr sys_dispatch9
        bra 2b
4:      ldx #SYS11_BANK
        stx RAM_BANK
        jsr sys_dispatch11
        bra 2b
5:      ldx #SYS13_BANK
        stx RAM_BANK
        jsr sys_dispatch13
        bra 2b

; ---- CATCH ---------------------------------------------------------------
; CATCH ( xt -- 0 | n ), from the kernel's w_catch: runs xt under a frame
; like forth_execute's. If it ends normally, 0 goes on its data stack.
; If an error or THROW stops it, f_abort unwinds to this frame (the 6502
; stack, the C stack, the registers and the bank as they were), and
; CATCH puts back the data stack (without xt) and the loop stack as it
; found them, then pushes the error's Forth 2012 code (err_std), or for
; THROW the number thrown. STATE and the input line aren't touched.
; A word that ends normally with the data stack over- or underflowed is
; caught as that error (-3, -4): compiled code only checks the stack at
; a loop's back edge, so it would otherwise go unnoticed until later.
        .globl r_catch, err_std
r_catch:
        jsr r_rs_chk            ; a frame takes 8 bytes of the 6502 stack
        lda 0,x                 ; xt
        sta f_w
        lda 1,x
        sta f_w+1
        inx
        inx
        phx                     ; the data stack, for an error
        lda mos8(f_lsp)
        pha                     ; and the loop stack
        stx mos8(f_dsp)
        jsr catch_run           ; A = 0, or the error
        tay                     ; (fr_pop's ldx #0 left Z set: test A)
        bne 3f
        ldx mos8(f_dsp)         ; ended normally: is the data stack sound?
        ldy #ERR_DSUNDER
        cpx #<(f_stack+65)      ; below empty (DSP0)
        bcs 3f
        ldy #ERR_DSOVER
        cpx #<(f_stack+8)       ; past DS_LOW
        bcs 2f
3:      pla
        sta mos8(f_lsp)
        plx
        dex
        dex
        stz f_err               ; caught: no error being unwound
        cpy #ERR_THROW
        bne 1f
        lda f_throw
        sta 0,x
        lda f_throw+1
        sta 1,x
        rts
1:      lda err_std-1,y         ; one byte: every code is -1 to -128
        sta 0,x
        lda #$ff
        sta 1,x
        rts
2:      pla                     ; ended normally: X is where xt left it
        pla
        dex
        dex
        stz 0,x
        stz 1,x
        rts

catch_run:
        jsr fr_push
        jsr r_xt_decode
        ldx mos8(f_dsp)
        jsr fr_jump
        stx mos8(f_dsp)
        lda #0
        jmp fr_pop

; The Forth 2012 THROW code (its table 9.1) for each error number, from 1
err_std:
        .byte -7                ; 1 ERR_LOOPS: DO loops nested too deeply
        .byte -10               ; 2 ERR_DIV0: division by zero
        .byte -5                ; 3 ERR_RSTACK: return stack overflow
        .byte -3                ; 4 ERR_DSOVER: stack overflow
        .byte -4                ; 5 ERR_DSUNDER: stack underflow
        .byte -13               ; 6 ERR_UNDEF: undefined word
        .byte -14               ; 7 ERR_CONLY: compile-only word interpreted
        .byte -22               ; 8 ERR_STRUCT: control structure mismatch
        .byte -8                ; 9 ERR_DEFLONG: dictionary overflow
        .byte -8                ; 10 ERR_CODEFULL: dictionary overflow
        .byte -16               ; 11 ERR_NONAME: zero-length name
        .byte -8                ; 12 ERR_DATAFULL: dictionary overflow
        .byte -8                ; 13 ERR_DICTFULL: dictionary overflow
        .byte -1                ; 14 ERR_ABORT: ABORT
        .byte -19               ; 15 ERR_NAMELONG: name too long
        .byte -31               ; 16 ERR_NOTCREATE: >BODY on a non-CREATE word
        .byte -18               ; 17 ERR_STRLONG: parsed string overflow
        .byte 0                 ; 18 ERR_THROW: (f_throw instead)
        .byte -17               ; 19 ERR_PICTURE: pictured output overflow
        .byte -2                ; 20 ERR_ABORTQ: ABORT"
        .byte -32               ; 21 ERR_NOTVALUE: invalid name argument
        .byte -32               ; 22 ERR_NOTDEFER: invalid name argument
        .byte -9                ; 23 ERR_DEFERUNSET: invalid memory address
                                ;    (Forth 2012 leaves it ambiguous)
        .byte -56               ; 24 ERR_QUIT: QUIT
        .byte -9                ; 25 ERR_DATAUNDER: invalid memory address
        .byte -11               ; 26 ERR_RANGE: result out of range
        .byte -38               ; 27 ERR_NOFILE: non-existent file
        .byte -37               ; 28 ERR_FILEIO: file I/O exception
        .byte -38               ; 29 ERR_NOINCLUDE: non-existent file
        .byte -21               ; 30 ERR_SONG: unsupported operation (no room)
        .byte -11               ; 31 ERR_FENCE: result out of range (the turtle)
        .byte -21               ; 32 ERR_SPRITE: unsupported operation (no room)

; ---- DOES> ---------------------------------------------------------------
; Compiled by DOES>: jsr r_does, and the DOES> part straight after it.
; Run by the defining word, once CREATE has made the new word: the
; return address (minus one) is where the DOES> part starts, in the code
; bank now mapped. Its xt goes on the data stack for (does), sys3.c's
; do_does, which makes the new word run it. Taking the return address
; off the 6502 stack means f_sys's rts returns from the defining word
; itself: the DOES> part doesn't run now, only when the new word does.
        .globl r_does
r_does: pla                     ; the DOES> part's address - 1
        clc
        adc #1
        sta f_w
        pla
        adc #0
        and #$1f                ; xt: (bank - DICT0) << 13 | address & $1FFF
        sta f_w+1
        lda RAM_BANK
        sec
        sbc #DICT0
        asl
        asl
        asl
        asl
        asl
        ora f_w+1
        dex
        dex
        sta 1,x
        lda f_w
        sta 0,x
        lda #S_DOES_RT
        jmp f_sys

; ---- calls between code banks ------------------------------------------
; r_xt_decode: f_w = an xt. Maps its bank and makes f_w its address.
r_xt_decode:
        lda f_w+1
        lsr
        lsr
        lsr
        lsr
        lsr
        clc
        adc #DICT0
        sta RAM_BANK
        lda f_w+1
        and #$1f
        ora #$a0
        sta f_w+1
        rts

; Compiled code: jsr r_farcall / .byte bank / .short target.
        .globl r_farcall
r_farcall:
        pla
        sta mos8(f_fp)
        pla
        sta mos8(f_fp+1)
        jsr r_rs_chk
        ldy #1
        lda (mos8(f_fp)),y
        sta f_t
        iny
        lda (mos8(f_fp)),y
        sta f_w
        iny
        lda (mos8(f_fp)),y
        sta f_w+1
        clc                     ; return past the 3 inline bytes
        lda mos8(f_fp)
        adc #3
        tay
        lda mos8(f_fp+1)
        adc #0
        pha
        phy
        lda RAM_BANK
        pha
        lda #>(far_back-1)
        pha
        lda #<(far_back-1)
        pha
        lda f_t
        sta RAM_BANK
        jmp (f_w)

far_back:
        pla
        sta RAM_BANK
        rts

; EXECUTE ( xt -- ), from the kernel.
        .globl r_execute
r_execute:
        lda 0,x
        sta f_w
        lda 1,x
        sta f_w+1
        inx
        inx
        jsr r_rs_chk
        lda RAM_BANK
        pha
        lda #>(far_back-1)
        pha
        lda #<(far_back-1)
        pha
        jsr r_xt_decode
        jmp (f_w)

; The return stack check, before a call that could recurse.
        .globl r_rs_chk
r_rs_chk:
        stx f_tmpx
        tsx
        cpx #RS_LOW
        ldx f_tmpx
        bcc 1f
        rts
1:      lda #ERR_RSTACK
        jmp f_abort

; The data stack check failed at a loop's back edge: which way?
        .globl r_ds_err
r_ds_err:
        cpx #<(f_stack+8)
        bcc 1f
        lda #ERR_DSUNDER
        jmp f_abort
1:      lda #ERR_DSOVER
        jmp f_abort

; ---- the data bank -------------------------------------------------------
; ---- @ ! C@ C! +! on a data-bank address fixed when compiled: the address
; comes in Y (low) and A (high). The compiler uses these for a variable
; or other literal address followed by the word.
        .globl r_fetch_ya, r_store_ya, r_cfetch_ya, r_cstore_ya, r_pstore_ya
r_fetch_ya:
        jsr r_ya_map
        dex
        dex
        lda (mos8(f_tmp))
        sta 0,x
        ldy #1
        lda (mos8(f_tmp)),y
        sta 1,x
        bra r_ya_unmap

r_store_ya:
        jsr r_ya_map
        lda 0,x
        sta (mos8(f_tmp))
        ldy #1
        lda 1,x
        sta (mos8(f_tmp)),y
        inx
        inx
        bra r_ya_unmap

r_cfetch_ya:
        jsr r_ya_map
        dex
        dex
        lda (mos8(f_tmp))
        sta 0,x
        stz 1,x
        bra r_ya_unmap

r_pstore_ya:
        jsr r_ya_map
        clc
        lda (mos8(f_tmp))
        adc 0,x
        sta (mos8(f_tmp))
        ldy #1
        lda (mos8(f_tmp)),y
        adc 1,x
        sta (mos8(f_tmp)),y
        inx
        inx
        bra r_ya_unmap

r_cstore_ya:
        jsr r_ya_map
        lda 0,x
        sta (mos8(f_tmp))
        inx
        inx
r_ya_unmap:
        lda f_savb
        sta RAM_BANK
        rts

r_ya_map:
        sty mos8(f_tmp)
        sta mos8(f_tmp+1)
        lda RAM_BANK
        sta f_savb
        lda #DATA_BANK
        sta RAM_BANK
        rts

        .globl r_fetch_far, r_store_far, r_cfetch_far, r_cstore_far, r_pstore
r_fetch_far:
        lda RAM_BANK
        sta f_savb
        lda #DATA_BANK
        sta RAM_BANK
        lda (0,x)
        tay
        inc 0,x
        bne 1f
        inc 1,x
1:      lda (0,x)
        sta 1,x
        sty 0,x
        lda f_savb
        sta RAM_BANK
        rts

r_store_far:
        lda RAM_BANK
        sta f_savb
        lda #DATA_BANK
        sta RAM_BANK
        lda 2,x
        sta (0,x)
        inc 0,x
        bne 1f
        inc 1,x
1:      lda 3,x
        sta (0,x)
        lda f_savb
        sta RAM_BANK
        rts

r_cfetch_far:
        lda RAM_BANK
        sta f_savb
        lda #DATA_BANK
        sta RAM_BANK
        lda (0,x)
        sta 0,x
        stz 1,x
        lda f_savb
        sta RAM_BANK
        rts

r_cstore_far:
        lda RAM_BANK
        sta f_savb
        lda #DATA_BANK
        sta RAM_BANK
        lda 2,x
        sta (0,x)
        lda f_savb
        sta RAM_BANK
        rts

; +! ( n addr -- ), near or far; the kernel drops the two cells.
r_pstore:
        lda 1,x
        cmp #$a0
        bcc 2f
        lda RAM_BANK
        sta f_savb
        lda #DATA_BANK
        sta RAM_BANK
        jsr 2f
        lda f_savb
        sta RAM_BANK
        rts
2:      clc
        lda (0,x)
        adc 2,x
        sta (0,x)
        inc 0,x                 ; inc and bne keep the carry
        bne 3f
        inc 1,x
3:      lda (0,x)
        adc 3,x
        sta (0,x)
        rts
