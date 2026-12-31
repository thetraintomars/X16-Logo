; kernel.s — the Forth kernel: the primitives every code bank holds.
;
; Linked at $A000 in bank 9 (the first code bank). At start-up the
; system copies the kernel, and the stubs it adds after it, to the
; start of every other code bank, so a primitive has the same address
; in every bank and compiled code can always reach it with a plain jsr,
; or copy its body inline.
;
; Registers: X is the data stack pointer, into zero page. The stack
; grows down; the top cell is 0,x (low byte) and 1,x (high byte), the
; next 2,x and 3,x. A and Y are free. Cells are 16 bits.
;
; A word marked INLINE below may be copied into a definition instead of
; called: its body must not branch outside itself, and its last
; instruction is the rts, which the copy leaves out. ALWAYS means the
; word only works inline (it uses the return stack itself).
;
; Prototype, December 2026. Written for this project, with Tali Forth 2
; (public domain) as a guide to the 65C02 techniques.

RAM_BANK = $00

        .include "forth.inc"

        .section .fkernel.text,"ax",@progbits
        .globl k_start
k_start:

; ---- stack words ---------------------------------------------------

        .globl fk_dup, fk_dup_end         ; INLINE
fk_dup:  dex
        dex
        lda DS+2,x
        sta DS+0,x
        lda DS+3,x
        sta DS+1,x
        rts
fk_dup_end:

        .globl fk_drop, fk_drop_end       ; INLINE
fk_drop: inx
        inx
        rts
fk_drop_end:

        .globl fk_swap, fk_swap_end       ; INLINE
fk_swap: lda DS+0,x
        ldy DS+2,x
        sta DS+2,x
        sty_a 0
        lda DS+1,x
        ldy DS+3,x
        sta DS+3,x
        sty_a 1
        rts
fk_swap_end:

        .globl fk_over, fk_over_end       ; INLINE
fk_over: dex
        dex
        lda DS+4,x
        sta DS+0,x
        lda DS+5,x
        sta DS+1,x
        rts
fk_over_end:

        .globl fk_rot, fk_rot_end         ; ( a b c -- b c a ) INLINE
fk_rot:  ldy DS+5,x
        lda DS+3,x
        sta DS+5,x
        lda DS+1,x
        sta DS+3,x
        sty_s 1
        ldy DS+4,x
        lda DS+2,x
        sta DS+4,x
        lda DS+0,x
        sta DS+2,x
        sty_a 0
        rts
fk_rot_end:

        .globl fk_nip, fk_nip_end         ; INLINE
fk_nip:  lda DS+0,x
        sta DS+2,x
        lda DS+1,x
        sta DS+3,x
        inx
        inx
        rts
fk_nip_end:

        .globl fk_tuck, fk_tuck_end       ; ( a b -- b a b ) INLINE
fk_tuck: dex
        dex
        lda DS+2,x              ; b
        sta DS+0,x
        ldy DS+4,x              ; a
        sta DS+4,x
        sty_a 2
        lda DS+3,x
        sta DS+1,x
        ldy DS+5,x
        sta DS+5,x
        sty_a 3
        rts
fk_tuck_end:

        .globl fk_2dup, fk_2dup_end       ; INLINE
fk_2dup: dex
        dex
        dex
        dex
        lda DS+4,x
        sta DS+0,x
        lda DS+5,x
        sta DS+1,x
        lda DS+6,x
        sta DS+2,x
        lda DS+7,x
        sta DS+3,x
        rts
fk_2dup_end:

        .globl fk_2drop, fk_2drop_end     ; INLINE
fk_2drop:
        inx
        inx
        inx
        inx
        rts
fk_2drop_end:

        .globl fk_qdup, fk_qdup_end       ; ?DUP INLINE
fk_qdup: lda DS+0,x
        ora DS+1,x
        beq 1f
        dex
        dex
        lda DS+2,x
        sta DS+0,x
        lda DS+3,x
        sta DS+1,x
1:      rts
fk_qdup_end:

; ---- arithmetic and logic --------------------------------------------

        .globl fk_plus, fk_plus_end       ; INLINE
fk_plus: clc
        lda DS+0,x
        adc DS+2,x
        sta DS+2,x
        lda DS+1,x
        adc DS+3,x
        sta DS+3,x
        inx
        inx
        rts
fk_plus_end:

        .globl fk_minus, fk_minus_end     ; INLINE
fk_minus:
        sec
        lda DS+2,x
        sbc DS+0,x
        sta DS+2,x
        lda DS+3,x
        sbc DS+1,x
        sta DS+3,x
        inx
        inx
        rts
fk_minus_end:

        .globl fk_1plus, fk_1plus_end     ; INLINE
fk_1plus:
        inc DS+0,x
        bne 1f
        inc DS+1,x
1:      rts
fk_1plus_end:

        .globl fk_1minus, fk_1minus_end   ; INLINE
fk_1minus:
        lda DS+0,x
        bne 1f
        dec DS+1,x
1:      dec DS+0,x
        rts
fk_1minus_end:

        .globl fk_2star, fk_2star_end     ; INLINE
fk_2star:
        asl DS+0,x
        rol DS+1,x
        rts
fk_2star_end:

        .globl fk_2slash, fk_2slash_end   ; INLINE
fk_2slash:
        lda DS+1,x
        cmp #$80                ; the sign into the carry
        ror DS+1,x
        ror DS+0,x
        rts
fk_2slash_end:

        .globl fk_and, fk_and_end         ; INLINE
fk_and:  lda DS+0,x
        and DS+2,x
        sta DS+2,x
        lda DS+1,x
        and DS+3,x
        sta DS+3,x
        inx
        inx
        rts
fk_and_end:

        .globl fk_or, fk_or_end           ; INLINE
fk_or:   lda DS+0,x
        ora DS+2,x
        sta DS+2,x
        lda DS+1,x
        ora DS+3,x
        sta DS+3,x
        inx
        inx
        rts
fk_or_end:

        .globl fk_xor, fk_xor_end         ; INLINE
fk_xor:  lda DS+0,x
        eor DS+2,x
        sta DS+2,x
        lda DS+1,x
        eor DS+3,x
        sta DS+3,x
        inx
        inx
        rts
fk_xor_end:

        .globl fk_invert, fk_invert_end   ; INLINE
fk_invert:
        lda DS+0,x
        eor #$ff
        sta DS+0,x
        lda DS+1,x
        eor #$ff
        sta DS+1,x
        rts
fk_invert_end:

        .globl fk_negate, fk_negate_end   ; INLINE
fk_negate:
        sec
        lda #0
        sbc DS+0,x
        sta DS+0,x
        lda #0
        sbc DS+1,x
        sta DS+1,x
        rts
fk_negate_end:

        .globl fk_abs, fk_abs_end         ; INLINE
fk_abs:  lda DS+1,x
        bpl 1f
        sec
        lda #0
        sbc DS+0,x
        sta DS+0,x
        lda #0
        sbc DS+1,x
        sta DS+1,x
1:      rts
fk_abs_end:

; ---- comparisons: true is -1, false 0 ------------------------------

        .globl fk_eq, fk_eq_end           ; = INLINE
fk_eq:   ldy #0
        lda DS+0,x
        cmp DS+2,x
        bne 1f
        lda DS+1,x
        cmp DS+3,x
        bne 1f
        dey
1:      inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_eq_end:

        .globl fk_ne, fk_ne_end           ; <> INLINE
fk_ne:   ldy #$ff
        lda DS+0,x
        cmp DS+2,x
        bne 1f
        lda DS+1,x
        cmp DS+3,x
        bne 1f
        iny
1:      inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_ne_end:

        .globl fk_lt, fk_lt_end           ; < signed INLINE
fk_lt:   ldy #0
        sec
        lda DS+2,x
        sbc DS+0,x
        lda DS+3,x
        sbc DS+1,x
        bvc 1f
        eor #$80
1:      bpl 2f
        dey
2:      inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_lt_end:

        .globl fk_gt, fk_gt_end           ; > signed INLINE
fk_gt:   ldy #0
        sec
        lda DS+0,x
        sbc DS+2,x
        lda DS+1,x
        sbc DS+3,x
        bvc 1f
        eor #$80
1:      bpl 2f
        dey
2:      inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_gt_end:

        .globl fk_ult, fk_ult_end         ; U< INLINE
fk_ult:  ldy #0
        lda DS+2,x
        cmp DS+0,x
        lda DS+3,x
        sbc DS+1,x
        bcs 1f
        dey
1:      inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_ult_end:

        .globl fk_0eq, fk_0eq_end         ; 0= INLINE
fk_0eq:  ldy #0
        lda DS+0,x
        ora DS+1,x
        bne 1f
        dey
1:      sty_a 0
        sty_a 1
        rts
fk_0eq_end:

        .globl fk_0lt, fk_0lt_end         ; 0< INLINE
fk_0lt:  ldy #0
        lda DS+1,x
        bpl 1f
        dey
1:      sty_a 0
        sty_a 1
        rts
fk_0lt_end:

        .globl fk_0gt, fk_0gt_end         ; 0> INLINE
fk_0gt:  ldy #0
        lda DS+1,x
        bmi 1f                  ; negative: false
        ora DS+0,x
        beq 1f                  ; zero: false
        dey
1:      sty_a 0
        sty_a 1
        rts
fk_0gt_end:

        .globl fk_ugt, fk_ugt_end         ; U> INLINE ( u1 u2 -- flag )
fk_ugt:  ldy #0
        lda DS+0,x              ; u2 - u1: borrows if u1 > u2
        cmp DS+2,x
        lda DS+1,x
        sbc DS+3,x
        bcs 1f
        dey
1:      inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_ugt_end:

        .globl fk_0ne, fk_0ne_end         ; 0<> INLINE
fk_0ne:  ldy #0
        lda DS+0,x
        ora DS+1,x
        beq 1f
        dey
1:      sty_a 0
        sty_a 1
        rts
fk_0ne_end:

; ---- memory ----------------------------------------------------------
; An address from $A000 up is in Forth's data bank, not this code bank:
; the resident helpers map it in for the access (code can't switch
; banks under its own feet).

        .globl fk_fetch, fk_fetch_end     ; @ INLINE
fk_fetch:
        lda DS+1,x
        cmp #$a0
        bcc 1f
        jsr r_fetch_far
        bra 2f
1:      fetch_cell              ; (forth.inc)
2:      rts
fk_fetch_end:

        .globl fk_store, fk_store_end     ; ! INLINE
fk_store:
        lda DS+1,x
        cmp #$a0
        bcc 1f
        jsr r_store_far
        bra 2f
1:      store_cell              ; (forth.inc)
2:      inx
        inx
        inx
        inx
        rts
fk_store_end:

        .globl fk_cfetch, fk_cfetch_end   ; C@ INLINE
fk_cfetch:
        lda DS+1,x
        cmp #$a0
        bcc 1f
        jsr r_cfetch_far
        bra 2f
1:      lda_ind 0
        sta DS+0,x
        stz DS+1,x
2:      rts
fk_cfetch_end:

        .globl fk_cstore, fk_cstore_end   ; C! INLINE
fk_cstore:
        lda DS+1,x
        cmp #$a0
        bcc 1f
        jsr r_cstore_far
        bra 2f
1:      lda DS+2,x
        sta_ind 0
2:      inx
        inx
        inx
        inx
        rts
fk_cstore_end:

        .globl fk_pstore, fk_pstore_end   ; +! INLINE
fk_pstore:
        jsr r_pstore
        inx
        inx
        inx
        inx
        rts
fk_pstore_end:

; ---- the return stack: the 6502's own; these work only inline --------

        .globl fk_tor, fk_tor_end         ; >R ALWAYS
fk_tor:  lda DS+1,x
        pha
        lda DS+0,x
        pha
        inx
        inx
        rts
fk_tor_end:

        .globl fk_rfrom, fk_rfrom_end     ; R> ALWAYS
fk_rfrom:
        dex
        dex
        pla
        sta DS+0,x
        pla
        sta DS+1,x
        rts
fk_rfrom_end:

        .globl fk_rfetch, fk_rfetch_end   ; R@ ALWAYS
fk_rfetch:
        stx mos8(f_tmp)
        tsx
        lda $0101,x
        ldy $0102,x
        ldx mos8(f_tmp)
        dex
        dex
        sta DS+0,x
        sty_a 1
        rts
fk_rfetch_end:

        .globl fk_2tor, fk_2tor_end       ; 2>R ( x1 x2 -- ) R: ( -- x1 x2 ) ALWAYS
fk_2tor: lda DS+3,x
        pha
        lda DS+2,x
        pha
        lda DS+1,x
        pha
        lda DS+0,x
        pha
        inx
        inx
        inx
        inx
        rts
fk_2tor_end:

        .globl fk_2rfrom, fk_2rfrom_end   ; 2R> ( -- x1 x2 ) ALWAYS
fk_2rfrom:
        dex
        dex
        dex
        dex
        pla
        sta DS+0,x
        pla
        sta DS+1,x
        pla
        sta DS+2,x
        pla
        sta DS+3,x
        rts
fk_2rfrom_end:

        .globl fk_2rfetch, fk_2rfetch_end ; 2R@ ( -- x1 x2 ) ALWAYS
fk_2rfetch:
        stx mos8(f_tmp)
        tsx
        lda $0101,x                     ; x2, on top
        sta mos8(f_tmp+1)
        lda $0102,x
        sta mos8(f_tmp+2)
        lda $0103,x                     ; x1
        ldy $0104,x
        ldx mos8(f_tmp)
        dex
        dex
        dex
        dex
        sta DS+2,x
        sty_a 3
        lda mos8(f_tmp+1)
        sta DS+0,x
        lda mos8(f_tmp+2)
        sta DS+1,x
        rts
fk_2rfetch_end:

        .globl fk_within, fk_within_end   ; WITHIN ( n lo hi -- flag ) INLINE
fk_within:                               ; (n - lo) u< (hi - lo)
        sec
        lda DS+0,x
        sbc DS+2,x
        sta mos8(f_tmp)
        lda DS+1,x
        sbc DS+3,x
        sta mos8(f_tmp+1)
        sec
        lda DS+4,x
        sbc DS+2,x
        tay
        lda DS+5,x
        sbc DS+3,x
        cpy mos8(f_tmp)                 ; A:Y - (hi - lo): carry clear if less
        sbc mos8(f_tmp+1)
        ldy #0
        bcs 1f
        dey
1:      inx
        inx
        inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_within_end:

; ---- counted loops ---------------------------------------------------
; The loop stack is four resident arrays indexed by f_lsp (1 up). Each
; level keeps counter = index - fudge, with fudge = limit xor $8000, so
; LOOP only adds 1 and stops when the add overflows (the V flag), and
; I is counter + fudge.

        .globl fk_do                     ; ( limit index -- ) called
fk_do:   ldy mos8(f_lsp)
        cpy #LOOP_MAX
        bcs 9f
        iny
        sty mos8(f_lsp)
        lda DS+3,x
        eor #$80
        sta lp_fhi,y
        lda DS+2,x
        sta lp_flo,y
        sec
        lda DS+0,x
        sbc lp_flo,y
        sta lp_clo,y
        lda DS+1,x
        sbc lp_fhi,y
        sta lp_chi,y
        inx
        inx
        inx
        inx
        rts
9:      lda #ERR_LOOPS
        jmp f_abort

        .globl fk_qdo                    ; ?DO: ( limit index -- ) Z set
fk_qdo:  lda DS+0,x                      ; and nothing pushed if equal
        cmp DS+2,x
        bne fk_do
        lda DS+1,x
        cmp DS+3,x
        bne fk_do
        inx
        inx
        inx
        inx
        lda #0                          ; Z set: skip the loop
        rts

        .globl fk_ploop                  ; +LOOP's step: ( n -- ), V set
fk_ploop:                                ; when the loop is done
        ldy mos8(f_lsp)
        clc
        lda lp_clo,y
        adc DS+0,x
        sta lp_clo,y
        lda lp_chi,y
        adc DS+1,x
        sta lp_chi,y
        inx                             ; inx keeps V
        inx
        rts

        .globl fk_i, fk_i_end             ; I INLINE
fk_i:    dex
        dex
        ldy mos8(f_lsp)
        clc
        lda lp_clo,y
        adc lp_flo,y
        sta DS+0,x
        lda lp_chi,y
        adc lp_fhi,y
        sta DS+1,x
        rts
fk_i_end:

        .globl fk_j, fk_j_end             ; J INLINE
fk_j:    dex
        dex
        ldy mos8(f_lsp)
        dey
        clc
        lda lp_clo,y
        adc lp_flo,y
        sta DS+0,x
        lda lp_chi,y
        adc lp_fhi,y
        sta DS+1,x
        rts
fk_j_end:

        .globl fk_unloop, fk_unloop_end   ; UNLOOP INLINE
fk_unloop:
        dec mos8(f_lsp)
        rts
fk_unloop_end:

; ---- multiply and divide ---------------------------------------------

        .globl fk_umstar                 ; UM* ( u1 u2 -- ud )
fk_umstar:
        lda DS+0,x
        sta mos8(f_tmp)
        lda DS+1,x
        sta mos8(f_tmp+1)
        stz mos8(f_tmp+2)
        stz mos8(f_tmp+3)
        ldy #16
1:      lda mos8(f_tmp)
        and #1
        beq 2f
        clc
        lda mos8(f_tmp+2)
        adc DS+2,x
        sta mos8(f_tmp+2)
        lda mos8(f_tmp+3)
        adc DS+3,x
        sta mos8(f_tmp+3)
        bra 3f
2:      clc
3:      ror mos8(f_tmp+3)
        ror mos8(f_tmp+2)
        ror mos8(f_tmp+1)
        ror mos8(f_tmp)
        dey
        bne 1b
        lda mos8(f_tmp)
        sta DS+2,x
        lda mos8(f_tmp+1)
        sta DS+3,x
        lda mos8(f_tmp+2)
        sta DS+0,x
        lda mos8(f_tmp+3)
        sta DS+1,x
        rts

        .globl fk_star                   ; *
fk_star: jsr fk_umstar
        inx
        inx
        rts

        .globl fk_ummod                  ; UM/MOD ( ud u -- urem uquot )
fk_ummod:
        lda DS+0,x
        ora DS+1,x
        bne 1f
        lda #ERR_DIV0
        jmp f_abort
1:      lda DS+4,x                      ; dividend low cell
        sta mos8(f_tmp)
        lda DS+5,x
        sta mos8(f_tmp+1)
        lda DS+2,x                      ; dividend high cell
        sta mos8(f_tmp+2)
        lda DS+3,x
        sta mos8(f_tmp+3)
        ldy #16
2:      asl mos8(f_tmp)
        rol mos8(f_tmp+1)
        rol mos8(f_tmp+2)
        rol mos8(f_tmp+3)
        bcs 3f                          ; a 17th bit: always subtract
        lda mos8(f_tmp+2)
        cmp DS+0,x
        lda mos8(f_tmp+3)
        sbc DS+1,x
        bcc 4f
3:      lda mos8(f_tmp+2)               ; carry is set here
        sbc DS+0,x
        sta mos8(f_tmp+2)
        lda mos8(f_tmp+3)
        sbc DS+1,x
        sta mos8(f_tmp+3)
        inc mos8(f_tmp)                 ; a 1 bit in the quotient
4:      dey
        bne 2b
        inx
        inx
        lda mos8(f_tmp+2)               ; remainder
        sta DS+2,x
        lda mos8(f_tmp+3)
        sta DS+3,x
        lda mos8(f_tmp)                 ; quotient
        sta DS+0,x
        lda mos8(f_tmp+1)
        sta DS+1,x
        rts

; /MOD ( n1 n2 -- rem quot ), symmetric: n1 made a double, then SM/REM.
        .globl fk_slmod
fk_slmod:
        lda DS+0,x                      ; ( n1 n2 ) -> ( n1 hi n2 )
        ldy DS+1,x
        dex
        dex
        sta DS+0,x
        sty_a 1
        lda #0                          ; hi: n1's sign
        ldy DS+5,x
        bpl 1f
        lda #$ff
1:      sta DS+2,x
        sta DS+3,x
        ; on into SM/REM

; SM/REM ( d n -- rem quot ), symmetric: the quotient rounds toward
; zero and the remainder has d's sign. |d| / |n| by UM/MOD, then the
; signs. ( d n ): n at 0,x, d's high cell at 2,x, its low cell at 4,x.
        .globl fk_smrem
fk_smrem:
        lda DS+1,x                      ; quotient sign: d xor n
        eor DS+3,x
        sta mos8(f_tmp+4)
        lda DS+3,x                      ; remainder sign: d
        sta mos8(f_tmp+5)
        lda DS+1,x                      ; |n|
        bpl 1f
        sec
        lda #0
        sbc DS+0,x
        sta DS+0,x
        lda #0
        sbc DS+1,x
        sta DS+1,x
1:      lda DS+3,x                      ; |d|
        bpl 2f
        sec
        lda #0
        sbc DS+4,x
        sta DS+4,x
        lda #0
        sbc DS+5,x
        sta DS+5,x
        lda #0
        sbc DS+2,x
        sta DS+2,x
        lda #0
        sbc DS+3,x
        sta DS+3,x
2:      jsr fk_ummod
        lda mos8(f_tmp+4)
        bpl 3f
        sec
        lda #0
        sbc DS+0,x
        sta DS+0,x
        lda #0
        sbc DS+1,x
        sta DS+1,x
3:      lda mos8(f_tmp+5)
        bpl 4f
        sec
        lda #0
        sbc DS+2,x
        sta DS+2,x
        lda #0
        sbc DS+3,x
        sta DS+3,x
4:      rts

; FM/MOD ( d n -- rem quot ), floored: the quotient rounds down and the
; remainder has n's sign. SM/REM, then if the remainder isn't 0 and its
; sign isn't n's: quotient - 1, remainder + n.
        .globl fk_fmmod
fk_fmmod:
        lda DS+1,x                      ; n, kept on the 6502 stack
        pha
        lda DS+0,x
        pha
        jsr fk_smrem
        pla
        sta mos8(f_tmp)
        pla
        sta mos8(f_tmp+1)
        lda DS+2,x                      ; remainder 0: done
        ora DS+3,x
        beq 1f
        lda DS+3,x                      ; signs equal: done
        eor mos8(f_tmp+1)
        bpl 1f
        lda DS+0,x                      ; quotient - 1
        bne 2f
        dec DS+1,x
2:      dec DS+0,x
        clc                             ; remainder + n
        lda DS+2,x
        adc mos8(f_tmp)
        sta DS+2,x
        lda DS+3,x
        adc mos8(f_tmp+1)
        sta DS+3,x
1:      rts

; M* ( n1 n2 -- d ): UM* on |n1| |n2|, then the sign of n1 xor n2.
        .globl fk_mstar
fk_mstar:
        lda DS+1,x
        eor DS+3,x
        pha                             ; the sign (UM* uses f_tmp..+3)
        lda DS+1,x
        bpl 1f
        sec
        lda #0
        sbc DS+0,x
        sta DS+0,x
        lda #0
        sbc DS+1,x
        sta DS+1,x
1:      lda DS+3,x
        bpl 2f
        sec
        lda #0
        sbc DS+2,x
        sta DS+2,x
        lda #0
        sbc DS+3,x
        sta DS+3,x
2:      jsr fk_umstar                    ; ( lo hi ): hi at 0,x
        pla
        bpl 3f
        sec                             ; negate the double
        lda #0
        sbc DS+2,x
        sta DS+2,x
        lda #0
        sbc DS+3,x
        sta DS+3,x
        lda #0
        sbc DS+0,x
        sta DS+0,x
        lda #0
        sbc DS+1,x
        sta DS+1,x
3:      rts

; */MOD ( n1 n2 n3 -- rem quot ): n1 * n2 as a double (M*), then SM/REM
; by n3, so the product doesn't overflow. */ ( n1 n2 n3 -- quot ).
        .globl fk_ssmod
fk_ssmod:
        lda DS+1,x                      ; n3, kept on the 6502 stack
        pha
        lda DS+0,x
        pha
        inx
        inx
        jsr fk_mstar
        dex
        dex
        pla
        sta DS+0,x
        pla
        sta DS+1,x
        jmp fk_smrem

        .globl fk_starslash
fk_starslash:
        jsr fk_ssmod
        lda DS+0,x                      ; NIP the remainder
        sta DS+2,x
        lda DS+1,x
        sta DS+3,x
        inx
        inx
        rts

        .globl fk_slash                  ; /
fk_slash:
        jsr fk_slmod
        lda DS+0,x
        sta DS+2,x
        lda DS+1,x
        sta DS+3,x
        inx
        inx
        rts

        .globl fk_mod                    ; MOD
fk_mod:  jsr fk_slmod
        inx
        inx
        rts

        .globl fk_stod, fk_stod_end       ; S>D ( n -- d ) INLINE
fk_stod: ldy #0
        lda DS+1,x
        bpl 1f
        dey
1:      dex
        dex
        sty_a 0
        sty_a 1
        rts
fk_stod_end:

        .globl fk_max, fk_max_end         ; MAX ( n1 n2 -- n ) INLINE
fk_max:  lda DS+2,x                      ; n1 - n2, signed: N if n1 < n2
        cmp DS+0,x
        lda DS+3,x
        sbc DS+1,x
        bvc 1f
        eor #$80
1:      bpl 2f                          ; n1 >= n2: keep n1
        lda DS+0,x
        sta DS+2,x
        lda DS+1,x
        sta DS+3,x
2:      inx
        inx
        rts
fk_max_end:

        .globl fk_min, fk_min_end         ; MIN ( n1 n2 -- n ) INLINE
fk_min:  lda DS+2,x
        cmp DS+0,x
        lda DS+3,x
        sbc DS+1,x
        bvc 1f
        eor #$80
1:      bmi 2f                          ; n1 < n2: keep n1
        lda DS+0,x
        sta DS+2,x
        lda DS+1,x
        sta DS+3,x
2:      inx
        inx
        rts
fk_min_end:

        .globl fk_lshift, fk_lshift_end   ; LSHIFT ( x u -- x ) INLINE
fk_lshift:
        ldy DS+0,x                      ; u (16 or more gives 0)
        inx
        inx
        tya
        beq 2f
1:      asl DS+0,x
        rol DS+1,x
        dey
        bne 1b
2:      rts
fk_lshift_end:

        .globl fk_rshift, fk_rshift_end   ; RSHIFT ( x u -- x ) INLINE
fk_rshift:
        ldy DS+0,x
        inx
        inx
        tya
        beq 2f
1:      lsr DS+1,x
        ror DS+0,x
        dey
        bne 1b
2:      rts
fk_rshift_end:

        .globl fk_2swap, fk_2swap_end     ; 2SWAP ( a b c d -- c d a b ) INLINE
fk_2swap:
        lda DS+0,x
        ldy DS+4,x
        sta DS+4,x
        sty_a 0
        lda DS+1,x
        ldy DS+5,x
        sta DS+5,x
        sty_a 1
        lda DS+2,x
        ldy DS+6,x
        sta DS+6,x
        sty_a 2
        lda DS+3,x
        ldy DS+7,x
        sta DS+7,x
        sty_a 3
        rts
fk_2swap_end:

        .globl fk_2over, fk_2over_end     ; 2OVER ( a b c d -- a b c d a b ) INLINE
fk_2over:
        dex
        dex
        dex
        dex
        lda DS+8,x
        sta DS+0,x
        lda DS+9,x
        sta DS+1,x
        lda DS+10,x
        sta DS+2,x
        lda DS+11,x
        sta DS+3,x
        rts
fk_2over_end:

        .globl fk_cellplus, fk_cellplus_end ; CELL+ INLINE
fk_cellplus:
        clc
        lda DS+0,x
        adc #2
        sta DS+0,x
        bcc 1f
        inc DS+1,x
1:      rts
fk_cellplus_end:

        .globl fk_noop, fk_noop_end       ; CHARS ALIGN ALIGNED: nothing INLINE
fk_noop: rts
fk_noop_end:

; ---- the Double-Number word set ---------------------------------------
; A double is two cells, the high one on top: ( lo hi ), so the high
; cell is at 0,x and the low at 2,x; a second double under it is at
; 4,x (high) and 6,x (low).

        .globl fk_dplus, fk_dplus_end     ; D+ ( d1 d2 -- d3 ) INLINE
fk_dplus:
        clc
        lda DS+6,x
        adc DS+2,x
        sta DS+6,x
        lda DS+7,x
        adc DS+3,x
        sta DS+7,x
        lda DS+4,x
        adc DS+0,x
        sta DS+4,x
        lda DS+5,x
        adc DS+1,x
        sta DS+5,x
        inx
        inx
        inx
        inx
        rts
fk_dplus_end:

        .globl fk_dminus, fk_dminus_end   ; D- ( d1 d2 -- d3 ) INLINE
fk_dminus:
        sec
        lda DS+6,x
        sbc DS+2,x
        sta DS+6,x
        lda DS+7,x
        sbc DS+3,x
        sta DS+7,x
        lda DS+4,x
        sbc DS+0,x
        sta DS+4,x
        lda DS+5,x
        sbc DS+1,x
        sta DS+5,x
        inx
        inx
        inx
        inx
        rts
fk_dminus_end:

        .globl fk_dnegate, fk_dnegate_end ; DNEGATE INLINE
fk_dnegate:
        sec
        lda #0
        sbc DS+2,x
        sta DS+2,x
        lda #0
        sbc DS+3,x
        sta DS+3,x
        lda #0
        sbc DS+0,x
        sta DS+0,x
        lda #0
        sbc DS+1,x
        sta DS+1,x
        rts
fk_dnegate_end:

        .globl fk_dabs, fk_dabs_end       ; DABS INLINE
fk_dabs: lda DS+1,x
        bpl 1f
        sec
        lda #0
        sbc DS+2,x
        sta DS+2,x
        lda #0
        sbc DS+3,x
        sta DS+3,x
        lda #0
        sbc DS+0,x
        sta DS+0,x
        lda #0
        sbc DS+1,x
        sta DS+1,x
1:      rts
fk_dabs_end:

        .globl fk_d2star, fk_d2star_end   ; D2* INLINE
fk_d2star:
        asl DS+2,x
        rol DS+3,x
        rol DS+0,x
        rol DS+1,x
        rts
fk_d2star_end:

        .globl fk_d2slash, fk_d2slash_end ; D2/ INLINE (arithmetic: keeps the sign)
fk_d2slash:
        lda DS+1,x
        cmp #$80                        ; carry = the sign bit
        ror DS+1,x
        ror DS+0,x
        ror DS+3,x
        ror DS+2,x
        rts
fk_d2slash_end:

        .globl fk_d0lt, fk_d0lt_end       ; D0< ( d -- flag ) INLINE
fk_d0lt: ldy #0
        lda DS+1,x
        bpl 1f
        dey
1:      inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_d0lt_end:

        .globl fk_d0eq, fk_d0eq_end       ; D0= ( d -- flag ) INLINE
fk_d0eq: ldy #0
        lda DS+0,x
        ora DS+1,x
        ora DS+2,x
        ora DS+3,x
        bne 1f
        dey
1:      inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_d0eq_end:

        .globl fk_deq, fk_deq_end         ; D= ( d1 d2 -- flag ) INLINE
fk_deq:  ldy #0
        lda DS+0,x
        cmp DS+4,x
        bne 1f
        lda DS+1,x
        cmp DS+5,x
        bne 1f
        lda DS+2,x
        cmp DS+6,x
        bne 1f
        lda DS+3,x
        cmp DS+7,x
        bne 1f
        dey
1:      inx
        inx
        inx
        inx
        inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_deq_end:

        .globl fk_dlt, fk_dlt_end         ; D< ( d1 d2 -- flag ) INLINE, signed
fk_dlt:  ldy #0                          ; first: LDY would set N
        sec                             ; d1 - d2, for the flags
        lda DS+6,x
        sbc DS+2,x
        lda DS+7,x
        sbc DS+3,x
        lda DS+4,x
        sbc DS+0,x
        lda DS+5,x
        sbc DS+1,x
        bvc 1f
        eor #$80
1:      bpl 2f
        dey
2:      inx
        inx
        inx
        inx
        inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_dlt_end:

        .globl fk_dult, fk_dult_end       ; DU< ( ud1 ud2 -- flag ) INLINE
fk_dult:
        sec                             ; d1 - d2, for the flags
        lda DS+6,x
        sbc DS+2,x
        lda DS+7,x
        sbc DS+3,x
        lda DS+4,x
        sbc DS+0,x
        lda DS+5,x
        sbc DS+1,x
        ldy #0
        bcs 1f                          ; no borrow: not less
        dey
1:      inx
        inx
        inx
        inx
        inx
        inx
        sty_a 0
        sty_a 1
        rts
fk_dult_end:

        .globl fk_dtos, fk_dtos_end       ; D>S ( d -- n ) INLINE
fk_dtos: inx
        inx
        rts
fk_dtos_end:

; DMAX DMIN ( d1 d2 -- d ): d1 < d2 (signed) decides whether d2 is
; copied over d1
        .globl fk_dmax, fk_dmax_end       ; DMAX INLINE
fk_dmax:
        sec                             ; d1 - d2, for the flags
        lda DS+6,x
        sbc DS+2,x
        lda DS+7,x
        sbc DS+3,x
        lda DS+4,x
        sbc DS+0,x
        lda DS+5,x
        sbc DS+1,x
        bvc 1f
        eor #$80
1:      bpl 2f                          ; d1 >= d2: keep d1
        lda DS+0,x
        sta DS+4,x
        lda DS+1,x
        sta DS+5,x
        lda DS+2,x
        sta DS+6,x
        lda DS+3,x
        sta DS+7,x
2:      inx
        inx
        inx
        inx
        rts
fk_dmax_end:

        .globl fk_dmin, fk_dmin_end       ; DMIN INLINE
fk_dmin:
        sec                             ; d1 - d2, for the flags
        lda DS+6,x
        sbc DS+2,x
        lda DS+7,x
        sbc DS+3,x
        lda DS+4,x
        sbc DS+0,x
        lda DS+5,x
        sbc DS+1,x
        bvc 1f
        eor #$80
1:      bmi 2f                          ; d1 < d2: keep d1
        lda DS+0,x
        sta DS+4,x
        lda DS+1,x
        sta DS+5,x
        lda DS+2,x
        sta DS+6,x
        lda DS+3,x
        sta DS+7,x
2:      inx
        inx
        inx
        inx
        rts
fk_dmin_end:

        .globl fk_2rot, fk_2rot_end       ; 2ROT ( d1 d2 d3 -- d2 d3 d1 ) INLINE
fk_2rot:
        lda DS+8,x
        ldy DS+4,x
        sty_s 8
        ldy DS+0,x
        sty_s 4
        sta DS+0,x
        lda DS+9,x
        ldy DS+5,x
        sty_s 9
        ldy DS+1,x
        sty_s 5
        sta DS+1,x
        lda DS+10,x
        ldy DS+6,x
        sty_s 10
        ldy DS+2,x
        sty_s 6
        sta DS+2,x
        lda DS+11,x
        ldy DS+7,x
        sty_s 11
        ldy DS+3,x
        sty_s 7
        sta DS+3,x
        rts
fk_2rot_end:

        .globl fk_slstring, fk_slstring_end ; /STRING ( a u n -- a+n u-n ) INLINE
fk_slstring:
        clc
        lda DS+4,x
        adc DS+0,x
        sta DS+4,x
        lda DS+5,x
        adc DS+1,x
        sta DS+5,x
        sec
        lda DS+2,x
        sbc DS+0,x
        sta DS+2,x
        lda DS+3,x
        sbc DS+1,x
        sta DS+3,x
        inx
        inx
        rts
fk_slstring_end:

; ---- Facility, Programming-Tools ---------------------------------------

PLOT = $FFF0                            ; KERNAL: carry clear sets the cursor

        .globl fk_atxy                   ; AT-XY ( col row -- )
fk_atxy: ldy DS+2,x                      ; the column
        lda DS+0,x                      ; the row
        stx mos8(f_tmp)
        tax
        clc
        jsr PLOT
        ldx mos8(f_tmp)
        inx
        inx
        inx
        inx
        rts

; MS ( u -- ): u milliseconds, by counting cycles at 8 MHz (the X16's
; speed): 250 rounds of 32 cycles a millisecond. Interrupts make it a
; little longer, and so does drawing a moving turtle's trail.
        .globl fk_ms
fk_ms:   lda DS+0,x
        sta mos8(f_tmp)
        lda DS+1,x
        sta mos8(f_tmp+1)
        inx
        inx
1:      lda mos8(f_tmp)
        ora mos8(f_tmp+1)
        beq 4f
        lda forth_trail_any             ; a moving turtle's trail due:
        beq 5f                          ; drawn now (tmotion.c, through
        stx mos8(f_dsp)                 ; a resident stub; C keeps
        jsr forth_trails                ; f_tmp, Forth's)
        ldx mos8(f_dsp)
5:      lda mos8(f_lim)                 ; the STOP key (resident.s)
        inc a
        bne 6f
        jmp r_stopped
6:      ldy #250
2:      nop                             ; 13 nops, dey, bne: 32 cycles
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        dey
        bne 2b
        lda mos8(f_tmp)                 ; one millisecond less
        bne 3f
        dec mos8(f_tmp+1)
3:      dec mos8(f_tmp)
        bra 1b
4:      rts

; N>R ( x1 .. xn n -- ) R: ( -- x1 .. xn n ) and NR>: inline, as they
; work on the 6502 stack under the caller's return address. n < 128.
        .globl fk_ntor, fk_ntor_end       ; N>R ALWAYS INLINE
fk_ntor: ldy DS+0,x
        sty mos8(f_tmp)
        inx
        inx
1:      cpy #0
        beq 2f
        lda DS+1,x
        pha
        lda DS+0,x
        pha
        inx
        inx
        dey
        bra 1b
2:      lda #0
        pha
        lda mos8(f_tmp)
        pha
        rts
fk_ntor_end:

        .globl fk_nrfrom, fk_nrfrom_end   ; NR> ALWAYS INLINE
fk_nrfrom:
        pla                             ; n
        sta mos8(f_tmp)
        pla
        ldy mos8(f_tmp)
1:      cpy #0
        beq 2f
        dex
        dex
        pla
        sta DS+0,x
        pla
        sta DS+1,x
        dey
        bra 1b
2:      dex
        dex
        lda mos8(f_tmp)
        sta DS+0,x
        stz DS+1,x
        rts
fk_nrfrom_end:

        .globl fk_mplus, fk_mplus_end     ; M+ ( d n -- d ) INLINE
fk_mplus:
        clc
        lda DS+4,x
        adc DS+0,x
        sta DS+4,x
        lda DS+5,x
        adc DS+1,x
        sta DS+5,x
        ldy #0
        lda DS+1,x
        bpl 1f
        dey
1:      tya
        adc DS+2,x
        sta DS+2,x
        tya
        adc DS+3,x
        sta DS+3,x
        inx
        inx
        rts
fk_mplus_end:

; ---- far memory: resident.s does the work (it maps the banks; this code
; runs in a bank) ------------------------------------------------------
        .globl fk_ffetch, fk_ffetch_end   ; FAR@ ( fa -- x ) INLINE
fk_ffetch:
        jsr r_ffetch
        rts
fk_ffetch_end:
        .globl fk_fstore, fk_fstore_end   ; FAR! ( x fa -- ) INLINE
fk_fstore:
        jsr r_fstore
        rts
fk_fstore_end:
        .globl fk_fcfetch, fk_fcfetch_end ; FAR-C@ ( fa -- c ) INLINE
fk_fcfetch:
        jsr r_fcfetch
        rts
fk_fcfetch_end:
        .globl fk_fcstore, fk_fcstore_end ; FAR-C! ( c fa -- ) INLINE
fk_fcstore:
        jsr r_fcstore
        rts
fk_fcstore_end:
        .globl fk_fmove, fk_fmove_end     ; FAR-MOVE ( fa1 fa2 u -- ) INLINE
fk_fmove:
        jsr r_fmove
        rts
fk_fmove_end:
        .globl fk_ffill, fk_ffill_end     ; FAR-FILL ( fa u c -- ) INLINE
fk_ffill:
        jsr r_ffill
        rts
fk_ffill_end:

; ---- the rest ----------------------------------------------------------

        .globl fk_execute                ; EXECUTE ( xt -- )
fk_execute:
        jmp r_execute

        .globl fk_catch                  ; CATCH ( xt -- 0 | n ), resident.s
fk_catch:
        jmp r_catch

        .globl fk_emit                   ; EMIT ( c -- )
fk_emit: lda DS+0,x                      ; (fcon.c f_putc: the console)
        inx
        inx
        phx
        jsr f_putc
        plx
        rts

.ifdef FORTH_IN_LOGO
; ---- X16 Logo's fast SETPIXEL and PIXEL ------------------------------
; Inside Logo (2026-12-30) these are here, in the kernel, which every
; code bank holds, so they cost no resident RAM (Logo has little): f_x16
; (src/forth/lforth.s) jumps here from compiled code, whose bank is
; mapped. FORTH.PRG's are fx16.s's, the same but for the conditions: in
; x16-kit/gfx's 320x240 mode (gfx_m 0), with nothing XOR'd (gfx_xor 0:
; Logo's PENREVERSE) and the graphics shown (con_mode not SCREEN_TEXT,
; 0: Logo's SETPIXEL shows them, as a turtle does), and for SETPIXEL a
; colour below 256, the pixel's VRAM byte y * 320 + x is set or read
; through VERA's port 0, off-screen pixels left alone (PIXEL gives 0
; there). Anything else goes the usual way (lfx_slow: lforth31.c).

LK_VERA_ADDR_L = $9F20
LK_VERA_ADDR_M = $9F21
LK_VERA_ADDR_H = $9F22
LK_VERA_DATA0  = $9F23
LK_VERA_CTRL   = $9F25

; the pixel's address: y (0,x) and x (2,x) into VERA's address, port 0,
; no step; carry set if the pixel is off the screen (x >= 320, y >= 240)
lk_seek:
        lda DS+1,x              ; y over 255
        bne 9f
        lda DS+0,x
        cmp #240
        bcs 9f
        lda DS+3,x              ; x: below 256, or 256-319
        beq 1f
        cmp #1
        bne 9f
        lda DS+2,x
        cmp #64
        bcs 9f
1:      stz LK_VERA_CTRL        ; port 0
        lda DS+0,x              ; y * 64's high byte (y >> 2), first:
        lsr a                   ;   the shifts would lose the carry
        lsr a                   ;   from the low byte's sum
        sta mos8(f_tmp)
        lda DS+0,x              ; y * 64's low byte (y << 6) ...
        asl a
        asl a
        asl a
        asl a
        asl a
        asl a
        clc
        adc DS+2,x              ; ... + x's low byte
        sta LK_VERA_ADDR_L
        lda mos8(f_tmp)         ; the high byte + x's high + that carry
        adc DS+3,x              ;   (at most 59 + 1 + 1: no carry out)
        adc DS+0,x              ; + y * 256
        sta LK_VERA_ADDR_M
        lda #0                  ; the carry is bit 16; step 0
        adc #0
        sta LK_VERA_ADDR_H
        clc
        rts
9:      sec
        rts

; SETPIXEL ( x y colour -- )
        .globl lk_setpixel
lk_setpixel:
        lda con_mode            ; text only: the usual way, which shows
        beq 8f                  ;   the graphics
        lda gfx_m               ; 640x480, XOR, or a colour past 255:
        ora gfx_xor             ;   the usual way
        ora DS+1,x
        bne 8f
        inx                     ; 0,x y, 2,x x (the colour at -2,x)
        inx
        jsr lk_seek
        bcs 2f
        lda DS-2,x
        sta LK_VERA_DATA0
2:      inx                     ; drop y and x
        inx
        inx
        inx
        rts
8:      lda #X_SETPIXEL
        jmp lfx_slow

; PIXEL ( x y -- colour )
        .globl lk_pixel
lk_pixel:
        lda gfx_m               ; 640x480: the usual way
        beq 1f
        lda #X_PIXEL
        jmp lfx_slow
1:      jsr lk_seek
        lda #0
        bcs 2f                  ; off the screen: 0
        lda LK_VERA_DATA0
2:      inx                     ; ( colour ) in x's cell
        inx
        sta DS+0,x
        stz DS+1,x
        rts
.endif

        .globl k_end
k_end:
