; resident.s — the Forth prototype's resident machinery: zero page,
; the loop stack, error frames, calls between code banks, and access
; to the data bank. Everything that switches RAM_BANK is here, in
; ordinary RAM, never in a bank.

RAM_BANK = $00

        .include "forth.inc"

; ---- zero page ---------------------------------------------------------
; The data stack: DS_SPARE bytes spare below (so a loop body that
; pushes a few cells too many is caught at its back edge before it
; reaches anything else), the cells in use, DS_SPARE spare above for
; underflow: FSTACK_SIZE in all (forth.inc: 72, 28 cells; inside X16
; Logo in ordinary RAM, FORTH_DS_ABS).
        .section .zp.bss,"aw",@nobits
        .globl f_stack, f_dsp, f_lsp, f_tmp, f_fp
.ifndef FORTH_DS_ABS
f_stack: .zero FSTACK_SIZE
.else
        .globl f_ip
f_ip:   .zero 2         ; lda_ind and sta_ind's pointer (forth.inc)
.endif
f_dsp:  .zero 1         ; X, while C code runs
f_lsp:  .zero 1         ; the loop stack's top level (0: none)
f_tmp:  .zero 6         ; scratch for the primitives
f_fp:   .zero 2         ; the far call's inline bytes
        .globl f_lim
f_lim:  .zero 1         ; the loop check's low limit for X: DS_LOW, or $FF
                        ;   when the STOP key was pressed (r_keyhdl)

; ---- ordinary RAM -------------------------------------------------------
        .section .bss.forth,"aw",@nobits
.ifdef FORTH_DS_ABS
.ifndef FORTH_IN_LOGO
        .balign 128     ; (so DS+n,x never crosses a page: a cycle each; inside
.endif                  ;  X16 Logo its room matters more)
f_stack: .zero FSTACK_SIZE ; the data stack, here, not in zero page (forth.inc)
.endif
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
f_t2:   .zero 1         ; r_hash's
f_tmpx: .zero 1
f_savb: .zero 1
        .globl f_pg
f_pg:   .zero 1         ; data space pages 1-2: the bank compiled code asks for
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

; Compiled code's X16 words (lda #id / jsr f_x16) are the program's:
; FORTH.PRG's f_x16 is fx16.s's (2026-12-29: the core and X16 Logo
; give their own). It returns with the caller's bank and X as they
; were, as 2b above does.

; ---- CATCH ---------------------------------------------------------------
; CATCH ( xt -- 0 | n ), from the kernel's fk_catch: runs xt under a frame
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
        lda DS+0,x              ; xt
        sta f_w
        lda DS+1,x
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
        cpx #<(XS+FSTACK_SIZE-DS_SPARE+1) ; below empty (DSP0)
        bcs 3f
        ldy #ERR_DSOVER
        cpx #<(XS+DS_SPARE) ; past DS_LOW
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
        sta DS+0,x
        lda f_throw+1
        sta DS+1,x
        rts
1:      lda err_std-1,y         ; one byte: every code is -1 to -128
        sta DS+0,x
        lda #$ff
        sta DS+1,x
        rts
2:      pla                     ; ended normally: X is where xt left it
        pla
        dex
        dex
        stz DS+0,x
        stz DS+1,x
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
        .byte -9                ; 33 ERR_FARADDR: invalid memory address
        .byte -28               ; 34 ERR_STOP: user interrupt (the STOP key)
        .byte -9                ; 35 ERR_NOTARRAY: invalid memory address
        .byte -24               ; 36 ERR_ITEM: invalid numeric argument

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
        sta DS+1,x
        lda f_w
        sta DS+0,x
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
        lda DS+0,x
        sta f_w
        lda DS+1,x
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

; The STOP key's test (f_lim $FF: r_keyhdl) in place of r_rs_chk before
; a RECURSE that ; or EXIT made a jump (sys.c c_tail): such a word is a
; loop with no back edge and no stack growing, so it needs no return
; stack check, but must stop (2026-12-30: : forever recurse ; ran for
; ever). Ordinary recursion is left as it was (fib's calls). A is free.
        .globl r_stop_chk
r_stop_chk:
        lda mos8(f_lim)
        inc a                   ; $FF: stopped
        bne 1f
        jmp r_stopped
1:      rts

; The data stack check failed at a loop's back edge: which way? Or it
; was made to fail, f_lim $FF: the STOP key (r_keyhdl).
        .globl r_ds_err, r_stopped
r_ds_err:
        lda mos8(f_lim)
        inc a                   ; $FF: stopped
        bne 2f
r_stopped:                      ; (kernel.s MS too)
        lda #<(XS+DS_SPARE)     ; the limit back, so a CATCH can go on
        sta mos8(f_lim)
        lda #ERR_STOP
        jmp f_abort
2:      cpx #<(XS+DS_SPARE)
        bcc 1f
        lda #ERR_DSUNDER
        jmp f_abort
1:      lda #ERR_DSOVER
        jmp f_abort

; ---- the STOP key -----------------------------------------------------------
; The KERNAL's STOP ($FFE1) can only be asked between instructions, and
; asking costs: on a press it also closes the channels and empties the
; keyboard queue, so it can't be asked from an interrupt. Instead (as
; the X16 Reference's Editor chapter describes, "Custom Keyboard Keynum
; Code Handler", R43 on) the keyboard driver calls the vector at $032E
; from its interrupt for each key going down or up, before it becomes
; a character, with the key's number in A, and takes back what A then
; holds. r_keyhdl (put there at FORTH.PRG's start, or inside X16 Logo
; when Forth starts, and taken out at the end) sees C going down with Ctrl
; held (the KERNAL's kbdbuf_get_modifiers, $FEC0, bit 2: it only reads
; a byte) or Pause/Break, and sets f_lim to $FF; then it hands the key
; on to the handler that was there, unchanged, so the KERNAL queues
; the Ctrl+C as ever. Compiled loops find out at their next back edge.

KEYHDL     = $032E      ; the KERNAL's key handler vector
KBD_MODS   = $FEC0      ; kbdbuf_get_modifiers: A = the modifier bits
MOD_CTRL   = 4
KEY_C      = $30        ; x16-rom inc/keycode.inc's numbers (bit 7: up)
KEY_PAUSE  = $7E

        .section .bss.forth,"aw",@nobits
f_keyold: .zero 2       ; the handler before ours (0: ours not there)
.ifdef FORTH_TEST_STOP
f_irqold: .zero 2       ; (test builds) the interrupt routine before r_teststop
.endif

        .section .text.forth_res,"ax",@progbits
r_keyhdl:
        pha
        phx                     ; (X holds an extended key's second byte)
        cmp #KEY_PAUSE
        beq 1f
        cmp #KEY_C
        bne 2f
        jsr KBD_MODS
        and #MOD_CTRL
        beq 2f
1:      lda #$FF
        sta mos8(f_lim)
2:      plx
        pla
        jmp (f_keyold)

; Putting the handler in and out happens once or twice a run, so it is
; banked (SYS18_BANK's .fhdr, with the headers' routines: fcore.c's
; stubs forth_stop_on and forth_stop_off reach these), leaving only
; r_keyhdl, which the interrupt calls with any bank mapped, resident.
        .section .fhdr.text.forth_stop,"ax",@progbits
; void forth_stop_on_b(void): our handler in, once; f_lim at its usual
        .globl forth_stop_on_b, forth_stop_off_b, forth_stop_clear
forth_stop_on_b:
        lda #<(XS+DS_SPARE)
        sta mos8(f_lim)
        lda f_keyold+1
        bne 9f                  ; in already
        php
        sei                     ; (the vector is read in the interrupt)
        lda KEYHDL
        sta f_keyold
        lda KEYHDL+1
        sta f_keyold+1
        lda #<r_keyhdl
        sta KEYHDL
        lda #>r_keyhdl
        sta KEYHDL+1
.ifdef FORTH_TEST_STOP
        stz TEST_STOP
        lda CINV
        sta f_irqold
        lda CINV+1
        sta f_irqold+1
        lda #<r_teststop
        sta CINV
        lda #>r_teststop
        sta CINV+1
.endif
        plp
9:      rts

; void forth_stop_off_b(void): the old handler back, if ours is in
forth_stop_off_b:
        lda f_keyold+1
        beq 9f
        php
        sei
        lda f_keyold
        sta KEYHDL
        lda f_keyold+1
        sta KEYHDL+1
        stz f_keyold+1
.ifdef FORTH_TEST_STOP
        lda CINV                ; ours still first? (else whatever hooked
        cmp #<r_teststop        ;   in after us has gone, putting back
        bne 8f                  ;   what it found: the KERNAL's)
        lda CINV+1
        cmp #>r_teststop
        bne 8f
        lda f_irqold
        sta CINV
        lda f_irqold+1
        sta CINV+1
8:
.endif
        plp
9:      rts

        .section .text.forth_res,"ax",@progbits

.ifdef FORTH_TEST_STOP
; Test builds only (FORTH_TEST_STOP: FORTH.PRG's and Logo's test builds):
; x16emu's typed input goes straight into the keyboard queue, past the
; keyboard driver, so no test can press a key the handler sees. Instead
; a test stores n in TEST_STOP (C!: golden RAM, free in both programs),
; and n interrupts later this, ahead of the KERNAL's interrupt routine,
; calls the key handler as the driver would, with Pause/Break down.
CINV      = $0314       ; the KERNAL's interrupt vector
TEST_STOP = $04FF       ; interrupts to go (0: none)
r_teststop:
        lda TEST_STOP
        beq 1f
        dec TEST_STOP
        bne 1f
        lda #KEY_PAUSE
        jsr 2f
1:      jmp (f_irqold)
2:      jmp (KEYHDL)
.endif

; void forth_stop_clear(void): a press before now forgotten
forth_stop_clear:
        lda #<(XS+DS_SPARE)
        sta mos8(f_lim)
        rts

; ---- data space ------------------------------------------------------------
; 24 KB, $A000-$FFFF (2026-12-29): three pages of 8 KB, banks DATA_BANK
; (page 0, $A000-$BFFF) to DATA_BANK + 2, each seen in the window at
; $A000. Page 0 costs what the one data bank did; pages 1 and 2 have
; their bank and window address worked out (r_page), and a cell at a
; page's last byte, its two bytes in two banks, goes a byte at a time.

; ---- @ ! C@ C! +! on an address fixed when compiled: the address in Y
; (low) and A (high). Page 0's (r_*_ya) map DATA_BANK; pages 1 and 2's
; (r_*_yap) the bank the compiled code put in f_pg first, A then already
; the window's high byte (sys.c c_mem_fused works both out). A split
; cell is never compiled so.
        .macro ya_helpers sfx, map
        .globl r_fetch_ya\sfx, r_store_ya\sfx, r_cfetch_ya\sfx, r_cstore_ya\sfx, r_pstore_ya\sfx
r_fetch_ya\sfx:
        jsr \map
        dex
        dex
        lda (mos8(f_tmp))
        sta DS+0,x
        ldy #1
        lda (mos8(f_tmp)),y
        sta DS+1,x
        jmp r_ya_unmap
r_store_ya\sfx:
        jsr \map
        lda DS+0,x
        sta (mos8(f_tmp))
        ldy #1
        lda DS+1,x
        sta (mos8(f_tmp)),y
        inx
        inx
        jmp r_ya_unmap
r_cfetch_ya\sfx:
        jsr \map
        dex
        dex
        lda (mos8(f_tmp))
        sta DS+0,x
        stz DS+1,x
        jmp r_ya_unmap
r_pstore_ya\sfx:
        jsr \map
        clc
        lda (mos8(f_tmp))
        adc DS+0,x
        sta (mos8(f_tmp))
        ldy #1
        lda (mos8(f_tmp)),y
        adc DS+1,x
        sta (mos8(f_tmp)),y
        inx
        inx
        jmp r_ya_unmap
r_cstore_ya\sfx:
        jsr \map
        lda DS+0,x
        sta (mos8(f_tmp))
        inx
        inx
        jmp r_ya_unmap
        .endm

        ya_helpers , r_ya_map
        ya_helpers p, r_ya_mapp

r_ya_unmap:
        lda f_savb
        sta RAM_BANK
        rts

r_ya_map:                       ; page 0
        sty mos8(f_tmp)
        sta mos8(f_tmp+1)
        lda RAM_BANK
        sta f_savb
        lda #DATA_BANK
        sta RAM_BANK
        rts

r_ya_mapp:                      ; pages 1 and 2: the bank in f_pg
        sty mos8(f_tmp)
        sta mos8(f_tmp+1)
        lda RAM_BANK
        sta f_savb
        lda f_pg
        sta RAM_BANK
        rts

; r_page: for an address whose high byte is in A ($A0-$FF), its page's
; bank mapped, and A its high byte in the window ($A0-$BF). Keeps X, Y.
r_page: pha
        lsr
        lsr
        lsr
        lsr
        lsr                     ; 5, 6, 7 for $A0, $C0, $E0
        clc
        adc #DATA_BANK - 5
        sta RAM_BANK
        pla
        and #$1F
        ora #$A0
        rts

; ---- @ ! C@ C! +! with the address on the stack (0,x), $A000 and up:
; from the kernel's words. Page 0 below $BF00 takes the one-bank path
; at once; the rest finds out which case it is.
        .globl r_fetch_far, r_store_far, r_cfetch_far, r_cstore_far, r_pstore

; r_where: for a cell at 0,x: carry clear for page 0's plain path; else Z
; set if the cell is split (its low byte $FF, at a page's last), clear
; for a paged one
r_where:
        lda DS+1,x
        cmp #$BF
        bcc 9f                  ; page 0, not its last 256 bytes: plain
        bne 1f                  ; $C0 and up: pages 1 and 2
        lda DS+0,x              ; $BFxx: split at $BFFF, else plain
        cmp #$FF
        beq 8f
        clc
9:      rts
1:      and #$1F                ; pages 1, 2: split at $DFFF, $FFFF
        cmp #$1F
        bne 7f
        lda DS+0,x
        cmp #$FF
        beq 8f
7:      lda #1                  ; Z clear: paged
8:      sec
        rts

r_fetch_far:                    ; (A: the address's high byte, as the kernel has it)
        cmp #$BF                ; page 0 below $BF00: at once
        bcc 0f
        jsr r_where
        bcc 0f
        beq 5f
        lda RAM_BANK            ; a page's: its bank and window address
        sta f_savb
        lda DS+1,x
        jsr r_page
        sta DS+1,x
        bra 1f
0:      lda RAM_BANK            ; page 0, as the one data bank was
        sta f_savb
        lda #DATA_BANK
        sta RAM_BANK
1:      fetch_cell              ; (forth.inc)
        lda f_savb
        sta RAM_BANK
        rts
5:      lda DS+1,x              ; split: the high byte from the next page
        inc a                   ;   (high byte + 1, low byte 0)
        sta mos8(f_tmp+1)
        jsr r_cfetch_far        ; 0,x: the low byte
        lda DS+0,x
        sta mos8(f_tmp)
        stz DS+0,x
        lda mos8(f_tmp+1)
        sta DS+1,x
        jsr r_cfetch_far        ; 0,x: the high byte
        lda DS+0,x
        sta DS+1,x
        lda mos8(f_tmp)
        sta DS+0,x
        rts

r_store_far:                    ; (A: the address's high byte, as the kernel has it)
        cmp #$BF                ; page 0 below $BF00: at once
        bcc 0f
        jsr r_where
        bcc 0f
        beq 5f
        lda RAM_BANK
        sta f_savb
        lda DS+1,x
        jsr r_page
        sta DS+1,x
        bra 1f
0:      lda RAM_BANK
        sta f_savb
        lda #DATA_BANK
        sta RAM_BANK
1:      store_cell              ; (forth.inc)
        lda f_savb
        sta RAM_BANK
        rts
5:      jsr r_cstore_far        ; split: the low byte (2,x) here ...
        inc DS+1,x              ; ... the high byte at the next page's first
        stz DS+0,x
        lda DS+3,x
        sta DS+2,x
        jmp r_cstore_far

r_cfetch_far:
        lda RAM_BANK
        sta f_savb
        lda DS+1,x
        cmp #$C0
        bcs 1f
        lda #DATA_BANK          ; page 0
        sta RAM_BANK
        bra 2f
1:      jsr r_page
        sta DS+1,x
2:      lda_ind 0
        sta DS+0,x
        stz DS+1,x
        lda f_savb
        sta RAM_BANK
        rts

r_cstore_far:                   ; (the address on the stack kept)
        lda RAM_BANK
        sta f_savb
        lda DS+1,x
        cmp #$C0
        bcs 1f
        lda #DATA_BANK          ; page 0
        sta RAM_BANK
        lda DS+2,x
        sta_ind 0
        bra 2f
1:      pha
        jsr r_page
        sta DS+1,x
        lda DS+2,x
        sta_ind 0
        pla
        sta DS+1,x
2:      lda f_savb
        sta RAM_BANK
        rts

; +! ( n addr -- ), near or far; the kernel drops the two cells. A split
; cell: as @, + and ! (the stack one cell deeper meanwhile).
r_pstore:
        lda DS+1,x
        cmp #$a0
        bcc 3f                  ; ordinary RAM
        cmp #$BF                ; page 0 below $BF00: at once
        bcc 0f
        jsr r_where
        bcc 0f
        beq 6f
        lda RAM_BANK
        sta f_savb
        lda DS+1,x
        jsr r_page
        sta DS+1,x
        bra 1f
0:      lda RAM_BANK
        sta f_savb
        lda #DATA_BANK
        sta RAM_BANK
1:      jsr 3f
        lda f_savb
        sta RAM_BANK
        rts
6:      dex                     ; ( n addr addr )
        dex
        lda DS+2,x
        sta DS+0,x
        lda DS+3,x
        sta DS+1,x              ; (A: its high byte, for r_fetch_far)
        jsr r_fetch_far         ; ( n addr old )
        clc
        lda DS+0,x
        adc DS+4,x
        sta DS+4,x              ; ( new addr old ): the sum in n's place
        lda DS+1,x
        adc DS+5,x
        sta DS+5,x
        lda DS+2,x              ; ( new addr addr )
        sta DS+0,x
        lda DS+3,x
        sta DS+1,x
        lda DS+4,x              ; ( new new addr ): the order ! takes
        sta DS+2,x
        lda DS+5,x
        sta DS+3,x
        lda DS+1,x              ; (r_store_far wants the high byte in A)
        jsr r_store_far
        inx                     ; ( n addr ), for the kernel to drop
        inx
        rts
3:      clc
        lda_ind 0
        adc DS+2,x
        sta_ind 0
        inc DS+0,x              ; inc and bne keep the carry
        bne 4f
        inc DS+1,x
4:      lda_ind 0
        adc DS+3,x
        sta_ind 0
        rts

; ---- far memory (2026-12-29) -------------------------------------------
; FAR@ FAR! FAR-C@ FAR-C! FAR-MOVE FAR-FILL (kernel.s's words call these; far17.c has
; FAR-BUFFER: and FAR-UNUSED). A far address is a double, its high cell
; on top: byte offset o of RAM bank b is b * 8192 + o, so the bank is
; the high cell * 8 + the low cell's top 3 bits, seen at $A000 + the
; low 13. A high cell of 0 is an ordinary address instead: below $A000
; as it is (any bank mapped), from $A000 data space's banks (as d_peek).
; Each byte maps its own bank, so a far run crosses from one bank's
; $BFFF to the next one's $A000, and an ordinary one from $9FFF into
; data space's first bank. f_tmp holds the pointers, f_savb the bank
; that was mapped (put back at the end). A far address past the
; machine's banks (bank_top: on 512 KB banks 64 and up would be bank
; 0's again, the KERNAL's), or an ordinary one run on past $FFFF, is
; error -9 (r_ferr), before its byte is touched. Far addresses below
; bank 32 reach the system's own banks (code, data space, headers):
; reading is harmless, writing there breaks Forth.
; Inside X16 Logo (FORTH_IN_LOGO) none of this yet: Forth has no far
; banks there (its allocator owns none: src/forth/logo_forth_banks.h),
; so the words give -9 at once (below), and the 600-odd bytes stay out
; of Logo's resident RAM.
.ifdef FORTH_IN_LOGO
        .section .text.forth_res,"ax",@progbits
        .globl r_ffetch, r_fcfetch, r_fstore, r_fcstore, r_fmove, r_ffill
r_ffetch:
r_fcfetch:
r_fstore:
r_fcstore:
r_fmove:
r_ffill:
        lda #ERR_FARADDR
        jmp f_abort
.else
        .section .bss.forth,"aw",@nobits
fp_b:   .zero 1         ; r_fplace's bank, and its address's kind:
fp_n:   .zero 1         ;   1 an ordinary one (high cell 0), 0 far
fm_sb:  .zero 1         ; FAR-MOVE's source bank and kind
fm_sn:  .zero 1
fm_back: .zero 1        ; FAR-MOVE: 1 from the last byte back
fm_c:   .zero 1         ; FAR-FILL's byte

        .section .text.forth_res,"ax",@progbits

; no such far address: the bank put back, then the error
r_ferr: lda f_savb
        sta RAM_BANK
        lda #ERR_FARADDR
        jmp f_abort

; a cursor's new bank (A) after a bank's end, checked: Y its kind (0 far:
; below bank_top; 1 ordinary: within data space's three)
r_fbank:
        cpy #0
        bne 1f
        cmp bank_top
        bcs r_ferr
        rts
1:      cmp #DATA_BANK+3
        bcs r_ferr
        rts

; the far address at 0-3,x (not popped) -> fp_b, fp_n; its pointer in
; Y (low) and A (high); -9 if there's no such bank. f_savb must hold
; the bank mapped now (an ordinary address below $A000 keeps it).
r_fplace:
        stz fp_n
        lda DS+0,x
        ora DS+1,x
        bne 2f
        inc fp_n                ; high cell 0: an ordinary address
        lda DS+3,x
        cmp #$A0
        bcs 1f
        lda f_savb              ; below $A000: any bank will do
        sta fp_b
        ldy DS+2,x
        lda DS+3,x
        rts
1:      lsr a                   ; data space: page (hi >> 5) - 5
        lsr a
        lsr a
        lsr a
        lsr a
        clc
        adc #DATA_BANK-5
        bra 3f
2:      lda DS+1,x              ; far: a high cell of 32 and up is past bank 255
        bne r_ferr
        lda DS+0,x
        cmp #32
        bcs r_ferr
        lda DS+3,x              ; high cell * 8 + the top 3 bits
        lsr a
        lsr a
        lsr a
        lsr a
        lsr a
        sta fp_b
        lda DS+0,x
        asl a
        asl a
        asl a
        ora fp_b
        cmp bank_top
        bcs r_ferr
3:      sta fp_b
        ldy DS+2,x
        lda DS+3,x
        and #$1F
        ora #$A0
        rts

; on a byte, pointer p (zero page) in bank bk, of kind kind (fp_n's):
; past $BFFF into the next bank's $A000 (checked: r_fbank; uses Y); an
; ordinary address past $9FFF into data space
.macro fstep p, bk, kind
        inc \p
        bne 9f
        inc \p+1
        lda \p+1
        cmp #$C0
        bne 8f
        lda #$A0
        sta \p+1
        inc \bk
        lda \bk
        ldy \kind
        jsr r_fbank
        bra 9f
8:      cmp #$A0
        bne 9f
        lda #DATA_BANK
        sta \bk
9:
.endm

; back a byte: below $A000 into the bank before's $BFFF, except an
; ordinary address in data space's first bank, which goes on to $9FFF
.macro fback p, bk, kind
        lda \p
        bne 9f
        dec \p+1
        lda \p+1
        cmp #$9F
        bne 9f
        lda \kind
        beq 8f
        lda \bk
        cmp #DATA_BANK
        beq 9f
8:      lda #$BF
        sta \p+1
        dec \bk
9:      dec \p
.endm

; the far address on the stack popped, its bank mapped, its pointer in
; f_tmp
r_fat:
        lda RAM_BANK
        sta f_savb
        jsr r_fplace
        sty f_tmp
        sta f_tmp+1
        lda fp_b
        sta RAM_BANK
        inx                     ; (a double: 4 bytes)
        inx
        inx
        inx
        rts

r_fdone:
        lda f_savb
        sta RAM_BANK
        rts

        .globl r_ffetch, r_fcfetch, r_fstore, r_fcstore, r_fmove, r_ffill
r_ffetch:                       ; FAR@ ( fa -- x )
        jsr r_fat
        dex                     ; the cell
        dex
        lda (f_tmp)
        sta DS+0,x
        fstep f_tmp, fp_b, fp_n
        lda fp_b
        sta RAM_BANK
        lda (f_tmp)
        sta DS+1,x
        jmp r_fdone

r_fcfetch:                      ; FAR-C@ ( fa -- c )
        jsr r_fat
        dex
        dex
        lda (f_tmp)
        sta DS+0,x
        stz DS+1,x
        jmp r_fdone

r_fstore:                       ; FAR! ( x fa -- )
        jsr r_fat
        lda DS+0,x
        sta (f_tmp)
        fstep f_tmp, fp_b, fp_n
        lda fp_b
        sta RAM_BANK
        lda DS+1,x
        sta (f_tmp)
        inx
        inx
        jmp r_fdone

r_fcstore:                      ; FAR-C! ( c fa -- )
        jsr r_fat
        lda DS+0,x
        sta (f_tmp)
        inx
        inx
        jmp r_fdone

; FAR-MOVE ( fa1 fa2 u -- ): u bytes from fa1 to fa2, as MOVE: from the
; last byte back when fa2 is above fa1 (compared as 32-bit numbers;
; an ordinary address and a far one never overlap, either way does).
; f_tmp the source, f_tmp+2 the destination, f_tmp+4 the count.
r_fmove:
        lda RAM_BANK
        sta f_savb
        lda DS+0,x
        sta f_tmp+4
        lda DS+1,x
        sta f_tmp+5
        ora f_tmp+4
        bne 0f
        jmp 7f                  ; nothing to move
0:      stz fm_back
        sec                     ; fa1 - fa2: a borrow, fa2 is above
        lda DS+8,x
        sbc DS+4,x
        lda DS+9,x
        sbc DS+5,x
        lda DS+6,x
        sbc DS+2,x
        lda DS+7,x
        sbc DS+3,x
        bcs 1f
        inc fm_back             ; then both from their last byte: + u - 1
        lda DS+0,x
        bne 2f
        dec DS+1,x
2:      dec DS+0,x
        clc
        lda DS+4,x
        adc DS+0,x
        sta DS+4,x
        lda DS+5,x
        adc DS+1,x
        sta DS+5,x
        bcc 2f
        inc DS+2,x
        bne 2f
        inc DS+3,x
2:      clc
        lda DS+8,x
        adc DS+0,x
        sta DS+8,x
        lda DS+9,x
        adc DS+1,x
        sta DS+9,x
        bcc 1f
        inc DS+6,x
        bne 1f
        inc DS+7,x
1:      inx                     ; fa2: the destination
        inx
        jsr r_fplace
        sty f_tmp+2
        sta f_tmp+3
        lda fp_b
        pha
        lda fp_n
        pha
        inx                     ; fa1: the source
        inx
        inx
        inx
        jsr r_fplace
        sty f_tmp
        sta f_tmp+1
        lda fp_b
        sta fm_sb
        lda fp_n
        sta fm_sn
        pla                     ; fp_b, fp_n: the destination's from here
        sta fp_n
        pla
        sta fp_b
        dex                     ; (dropped with the rest at the end)
        dex
        dex
        dex
        dex
        dex
3:      lda fm_sb               ; a byte
        sta RAM_BANK
        lda (f_tmp)
        ldy fp_b
        sty RAM_BANK
        sta (f_tmp+2)
        lda fm_back
        bne 4f
        fstep f_tmp, fm_sb, fm_sn
        fstep f_tmp+2, fp_b, fp_n
        bra 5f
4:      fback f_tmp, fm_sb, fm_sn
        fback f_tmp+2, fp_b, fp_n
5:      lda f_tmp+4
        bne 6f
        dec f_tmp+5
6:      dec f_tmp+4
        lda f_tmp+4
        ora f_tmp+5
        beq 7f
        jmp 3b
7:      txa                     ; drop fa1 fa2 u
        clc
        adc #10
        tax
        jmp r_fdone

; FAR-FILL ( fa u c -- ): u bytes at fa set to c
r_ffill:
        lda RAM_BANK
        sta f_savb
        lda DS+0,x
        sta fm_c
        lda DS+2,x
        sta f_tmp+4
        lda DS+3,x
        sta f_tmp+5
        inx                     ; fa
        inx
        inx
        inx
        lda f_tmp+4
        ora f_tmp+5
        beq 7f
        jsr r_fplace
        sty f_tmp
        sta f_tmp+1
1:      lda fp_b
        sta RAM_BANK
        lda fm_c
        sta (f_tmp)
        fstep f_tmp, fp_b, fp_n
        lda f_tmp+4
        bne 6f
        dec f_tmp+5
6:      dec f_tmp+4
        lda f_tmp+4
        ora f_tmp+5
        bne 1b
7:      inx
        inx
        inx
        inx
        jmp r_fdone
.endif

; ---- the word headers (2026-12-29) --------------------------------------
; int16_t r_find(uint8_t len): the newest visible word whose name is the
; first len characters of hname (in lower case; the names are compared
; without case): its index, or -1. main.c's find's scan, resident so
; find needs little resident C (room for Forth inside Logo) and stays
; fast. The names are hashed (r_hash) into 256 buckets in HASH_BANK:
; heads at HASH_HEADS (a word's index, $FFFF none), each word's next in
; its bucket at HASH_NEXT, newest first (hdr18.c add_header_b puts a
; new word at the head), so a lookup looks at a few names, not all of
; them. For each: its flags in HDR_BANK (struct htab: xt[MAXW],
; val[MAXW], name[MAXW], flags[MAXW], ilen[MAXW]), then its name in
; NAME_BANK (a length byte, then the characters). The caller's bank is
; put back. f_tmp: a pointer, 2i, i; f_fp the name.
HT_NAME    = $A000 + 4*MAXW
HT_FLAGS   = $A000 + 6*MAXW
HASH_HEADS = $A000
HASH_NEXT  = $A200
        .section .text.forth_res,"ax",@progbits
        .globl r_find, r_hash

; uint8_t r_hash(uint8_t len): the bucket of hname's first len
; characters, any case: from len, each character from the last, rotate
; left and xor it in lower case. hdr18.c and r_find both use this one.
r_hash: tay
        beq 9f
1:      asl a                   ; rotate left
        adc #0
        sta f_t2
        lda hname-1,y
        cmp #'A'
        bcc 2f
        cmp #'Z'+1
        bcs 2f
        ora #$20
2:      eor f_t2
        dey
        bne 1b
9:      rts

r_find: sta f_t                 ; the length
        lda RAM_BANK
        sta f_savb
        lda f_t
        jsr r_hash
        asl a                   ; its head: HASH_HEADS + 2 * bucket
        sta mos8(f_tmp)
        lda #>HASH_HEADS
        adc #0
        sta mos8(f_tmp+1)
        lda #HASH_BANK
        sta RAM_BANK
        ldy #1
        lda (mos8(f_tmp)),y
        sta mos8(f_tmp+5)
        lda (mos8(f_tmp))
        sta mos8(f_tmp+4)
1:      lda mos8(f_tmp+5)       ; the end of the bucket ($FFFF)?
        cmp #$FF
        bne 2f
        jmp 8f
2:      lda mos8(f_tmp+4)       ; 2i
        asl a
        sta mos8(f_tmp+2)
        lda mos8(f_tmp+5)
        rol a
        sta mos8(f_tmp+3)
        clc                     ; its flags: HT_FLAGS + i
        lda mos8(f_tmp+4)
        adc #<HT_FLAGS
        sta mos8(f_tmp)
        lda mos8(f_tmp+5)
        adc #>HT_FLAGS
        sta mos8(f_tmp+1)
        lda #HDR_BANK
        sta RAM_BANK
        lda (mos8(f_tmp))       ; hidden (being defined)?
        and #F_HIDDEN
        bne 5f
        clc                     ; its name: $A000 + HT_NAME[i]
        lda mos8(f_tmp+2)
        adc #<HT_NAME
        sta mos8(f_tmp)
        lda mos8(f_tmp+3)
        adc #>HT_NAME
        sta mos8(f_tmp+1)
        ldy #1
        lda (mos8(f_tmp)),y
        clc
        adc #$A0
        sta mos8(f_fp+1)
        lda (mos8(f_tmp))
        sta mos8(f_fp)
        lda #NAME_BANK
        sta RAM_BANK
        lda (mos8(f_fp))
        cmp f_t
        bne 5f
        ldy f_t                 ; the characters, last first
        beq 7f
3:      lda (mos8(f_fp)),y
        cmp #'A'
        bcc 4f
        cmp #'Z'+1
        bcs 4f
        ora #$20                ; lower case
4:      cmp hname-1,y
        bne 5f
        dey
        bne 3b
7:      lda f_savb              ; found: i
        sta RAM_BANK
        lda mos8(f_tmp+4)
        ldx mos8(f_tmp+5)
        rts
5:      clc                     ; the next in the bucket: HASH_NEXT + 2i
        lda mos8(f_tmp+2)
        adc #<HASH_NEXT
        sta mos8(f_tmp)
        lda mos8(f_tmp+3)
        adc #>HASH_NEXT
        sta mos8(f_tmp+1)
        lda #HASH_BANK
        sta RAM_BANK
        ldy #1
        lda (mos8(f_tmp)),y
        tax
        lda (mos8(f_tmp))
        sta mos8(f_tmp+4)
        stx mos8(f_tmp+5)
        jmp 1b
8:      lda f_savb              ; none: -1
        sta RAM_BANK
        lda #$FF
        tax
        rts
