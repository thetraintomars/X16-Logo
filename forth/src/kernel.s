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

        .globl w_dup, w_dup_end         ; INLINE
w_dup:  dex
        dex
        lda 2,x
        sta 0,x
        lda 3,x
        sta 1,x
        rts
w_dup_end:

        .globl w_drop, w_drop_end       ; INLINE
w_drop: inx
        inx
        rts
w_drop_end:

        .globl w_swap, w_swap_end       ; INLINE
w_swap: lda 0,x
        ldy 2,x
        sta 2,x
        sty 0,x
        lda 1,x
        ldy 3,x
        sta 3,x
        sty 1,x
        rts
w_swap_end:

        .globl w_over, w_over_end       ; INLINE
w_over: dex
        dex
        lda 4,x
        sta 0,x
        lda 5,x
        sta 1,x
        rts
w_over_end:

        .globl w_rot, w_rot_end         ; ( a b c -- b c a ) INLINE
w_rot:  ldy 5,x
        lda 3,x
        sta 5,x
        lda 1,x
        sta 3,x
        sty 1,x
        ldy 4,x
        lda 2,x
        sta 4,x
        lda 0,x
        sta 2,x
        sty 0,x
        rts
w_rot_end:

        .globl w_nip, w_nip_end         ; INLINE
w_nip:  lda 0,x
        sta 2,x
        lda 1,x
        sta 3,x
        inx
        inx
        rts
w_nip_end:

        .globl w_tuck, w_tuck_end       ; ( a b -- b a b ) INLINE
w_tuck: dex
        dex
        lda 2,x                 ; b
        sta 0,x
        ldy 4,x                 ; a
        sta 4,x
        sty 2,x
        lda 3,x
        sta 1,x
        ldy 5,x
        sta 5,x
        sty 3,x
        rts
w_tuck_end:

        .globl w_2dup, w_2dup_end       ; INLINE
w_2dup: dex
        dex
        dex
        dex
        lda 4,x
        sta 0,x
        lda 5,x
        sta 1,x
        lda 6,x
        sta 2,x
        lda 7,x
        sta 3,x
        rts
w_2dup_end:

        .globl w_2drop, w_2drop_end     ; INLINE
w_2drop:
        inx
        inx
        inx
        inx
        rts
w_2drop_end:

        .globl w_qdup, w_qdup_end       ; ?DUP INLINE
w_qdup: lda 0,x
        ora 1,x
        beq 1f
        dex
        dex
        lda 2,x
        sta 0,x
        lda 3,x
        sta 1,x
1:      rts
w_qdup_end:

; ---- arithmetic and logic --------------------------------------------

        .globl w_plus, w_plus_end       ; INLINE
w_plus: clc
        lda 0,x
        adc 2,x
        sta 2,x
        lda 1,x
        adc 3,x
        sta 3,x
        inx
        inx
        rts
w_plus_end:

        .globl w_minus, w_minus_end     ; INLINE
w_minus:
        sec
        lda 2,x
        sbc 0,x
        sta 2,x
        lda 3,x
        sbc 1,x
        sta 3,x
        inx
        inx
        rts
w_minus_end:

        .globl w_1plus, w_1plus_end     ; INLINE
w_1plus:
        inc 0,x
        bne 1f
        inc 1,x
1:      rts
w_1plus_end:

        .globl w_1minus, w_1minus_end   ; INLINE
w_1minus:
        lda 0,x
        bne 1f
        dec 1,x
1:      dec 0,x
        rts
w_1minus_end:

        .globl w_2star, w_2star_end     ; INLINE
w_2star:
        asl 0,x
        rol 1,x
        rts
w_2star_end:

        .globl w_2slash, w_2slash_end   ; INLINE
w_2slash:
        lda 1,x
        cmp #$80                ; the sign into the carry
        ror 1,x
        ror 0,x
        rts
w_2slash_end:

        .globl w_and, w_and_end         ; INLINE
w_and:  lda 0,x
        and 2,x
        sta 2,x
        lda 1,x
        and 3,x
        sta 3,x
        inx
        inx
        rts
w_and_end:

        .globl w_or, w_or_end           ; INLINE
w_or:   lda 0,x
        ora 2,x
        sta 2,x
        lda 1,x
        ora 3,x
        sta 3,x
        inx
        inx
        rts
w_or_end:

        .globl w_xor, w_xor_end         ; INLINE
w_xor:  lda 0,x
        eor 2,x
        sta 2,x
        lda 1,x
        eor 3,x
        sta 3,x
        inx
        inx
        rts
w_xor_end:

        .globl w_invert, w_invert_end   ; INLINE
w_invert:
        lda 0,x
        eor #$ff
        sta 0,x
        lda 1,x
        eor #$ff
        sta 1,x
        rts
w_invert_end:

        .globl w_negate, w_negate_end   ; INLINE
w_negate:
        sec
        lda #0
        sbc 0,x
        sta 0,x
        lda #0
        sbc 1,x
        sta 1,x
        rts
w_negate_end:

        .globl w_abs, w_abs_end         ; INLINE
w_abs:  lda 1,x
        bpl 1f
        sec
        lda #0
        sbc 0,x
        sta 0,x
        lda #0
        sbc 1,x
        sta 1,x
1:      rts
w_abs_end:

; ---- comparisons: true is -1, false 0 ------------------------------

        .globl w_eq, w_eq_end           ; = INLINE
w_eq:   ldy #0
        lda 0,x
        cmp 2,x
        bne 1f
        lda 1,x
        cmp 3,x
        bne 1f
        dey
1:      inx
        inx
        sty 0,x
        sty 1,x
        rts
w_eq_end:

        .globl w_ne, w_ne_end           ; <> INLINE
w_ne:   ldy #$ff
        lda 0,x
        cmp 2,x
        bne 1f
        lda 1,x
        cmp 3,x
        bne 1f
        iny
1:      inx
        inx
        sty 0,x
        sty 1,x
        rts
w_ne_end:

        .globl w_lt, w_lt_end           ; < signed INLINE
w_lt:   ldy #0
        sec
        lda 2,x
        sbc 0,x
        lda 3,x
        sbc 1,x
        bvc 1f
        eor #$80
1:      bpl 2f
        dey
2:      inx
        inx
        sty 0,x
        sty 1,x
        rts
w_lt_end:

        .globl w_gt, w_gt_end           ; > signed INLINE
w_gt:   ldy #0
        sec
        lda 0,x
        sbc 2,x
        lda 1,x
        sbc 3,x
        bvc 1f
        eor #$80
1:      bpl 2f
        dey
2:      inx
        inx
        sty 0,x
        sty 1,x
        rts
w_gt_end:

        .globl w_ult, w_ult_end         ; U< INLINE
w_ult:  ldy #0
        lda 2,x
        cmp 0,x
        lda 3,x
        sbc 1,x
        bcs 1f
        dey
1:      inx
        inx
        sty 0,x
        sty 1,x
        rts
w_ult_end:

        .globl w_0eq, w_0eq_end         ; 0= INLINE
w_0eq:  ldy #0
        lda 0,x
        ora 1,x
        bne 1f
        dey
1:      sty 0,x
        sty 1,x
        rts
w_0eq_end:

        .globl w_0lt, w_0lt_end         ; 0< INLINE
w_0lt:  ldy #0
        lda 1,x
        bpl 1f
        dey
1:      sty 0,x
        sty 1,x
        rts
w_0lt_end:

        .globl w_0gt, w_0gt_end         ; 0> INLINE
w_0gt:  ldy #0
        lda 1,x
        bmi 1f                  ; negative: false
        ora 0,x
        beq 1f                  ; zero: false
        dey
1:      sty 0,x
        sty 1,x
        rts
w_0gt_end:

        .globl w_ugt, w_ugt_end         ; U> INLINE ( u1 u2 -- flag )
w_ugt:  ldy #0
        lda 0,x                 ; u2 - u1: borrows if u1 > u2
        cmp 2,x
        lda 1,x
        sbc 3,x
        bcs 1f
        dey
1:      inx
        inx
        sty 0,x
        sty 1,x
        rts
w_ugt_end:

        .globl w_0ne, w_0ne_end         ; 0<> INLINE
w_0ne:  ldy #0
        lda 0,x
        ora 1,x
        beq 1f
        dey
1:      sty 0,x
        sty 1,x
        rts
w_0ne_end:

; ---- memory ----------------------------------------------------------
; An address from $A000 up is in Forth's data bank, not this code bank:
; the resident helpers map it in for the access (code can't switch
; banks under its own feet).

        .globl w_fetch, w_fetch_end     ; @ INLINE
w_fetch:
        lda 1,x
        cmp #$a0
        bcc 1f
        jsr r_fetch_far
        bra 2f
1:      lda (0,x)
        tay
        inc 0,x
        bne 3f
        inc 1,x
3:      lda (0,x)
        sta 1,x
        sty 0,x
2:      rts
w_fetch_end:

        .globl w_store, w_store_end     ; ! INLINE
w_store:
        lda 1,x
        cmp #$a0
        bcc 1f
        jsr r_store_far
        bra 2f
1:      lda 2,x
        sta (0,x)
        inc 0,x
        bne 3f
        inc 1,x
3:      lda 3,x
        sta (0,x)
2:      inx
        inx
        inx
        inx
        rts
w_store_end:

        .globl w_cfetch, w_cfetch_end   ; C@ INLINE
w_cfetch:
        lda 1,x
        cmp #$a0
        bcc 1f
        jsr r_cfetch_far
        bra 2f
1:      lda (0,x)
        sta 0,x
        stz 1,x
2:      rts
w_cfetch_end:

        .globl w_cstore, w_cstore_end   ; C! INLINE
w_cstore:
        lda 1,x
        cmp #$a0
        bcc 1f
        jsr r_cstore_far
        bra 2f
1:      lda 2,x
        sta (0,x)
2:      inx
        inx
        inx
        inx
        rts
w_cstore_end:

        .globl w_pstore, w_pstore_end   ; +! INLINE
w_pstore:
        jsr r_pstore
        inx
        inx
        inx
        inx
        rts
w_pstore_end:

; ---- the return stack: the 6502's own; these work only inline --------

        .globl w_tor, w_tor_end         ; >R ALWAYS
w_tor:  lda 1,x
        pha
        lda 0,x
        pha
        inx
        inx
        rts
w_tor_end:

        .globl w_rfrom, w_rfrom_end     ; R> ALWAYS
w_rfrom:
        dex
        dex
        pla
        sta 0,x
        pla
        sta 1,x
        rts
w_rfrom_end:

        .globl w_rfetch, w_rfetch_end   ; R@ ALWAYS
w_rfetch:
        stx mos8(f_tmp)
        tsx
        lda $0101,x
        ldy $0102,x
        ldx mos8(f_tmp)
        dex
        dex
        sta 0,x
        sty 1,x
        rts
w_rfetch_end:

        .globl w_2tor, w_2tor_end       ; 2>R ( x1 x2 -- ) R: ( -- x1 x2 ) ALWAYS
w_2tor: lda 3,x
        pha
        lda 2,x
        pha
        lda 1,x
        pha
        lda 0,x
        pha
        inx
        inx
        inx
        inx
        rts
w_2tor_end:

        .globl w_2rfrom, w_2rfrom_end   ; 2R> ( -- x1 x2 ) ALWAYS
w_2rfrom:
        dex
        dex
        dex
        dex
        pla
        sta 0,x
        pla
        sta 1,x
        pla
        sta 2,x
        pla
        sta 3,x
        rts
w_2rfrom_end:

        .globl w_2rfetch, w_2rfetch_end ; 2R@ ( -- x1 x2 ) ALWAYS
w_2rfetch:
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
        sta 2,x
        sty 3,x
        lda mos8(f_tmp+1)
        sta 0,x
        lda mos8(f_tmp+2)
        sta 1,x
        rts
w_2rfetch_end:

        .globl w_within, w_within_end   ; WITHIN ( n lo hi -- flag ) INLINE
w_within:                               ; (n - lo) u< (hi - lo)
        sec
        lda 0,x
        sbc 2,x
        sta mos8(f_tmp)
        lda 1,x
        sbc 3,x
        sta mos8(f_tmp+1)
        sec
        lda 4,x
        sbc 2,x
        tay
        lda 5,x
        sbc 3,x
        cpy mos8(f_tmp)                 ; A:Y - (hi - lo): carry clear if less
        sbc mos8(f_tmp+1)
        ldy #0
        bcs 1f
        dey
1:      inx
        inx
        inx
        inx
        sty 0,x
        sty 1,x
        rts
w_within_end:

; ---- counted loops ---------------------------------------------------
; The loop stack is four resident arrays indexed by f_lsp (1 up). Each
; level keeps counter = index - fudge, with fudge = limit xor $8000, so
; LOOP only adds 1 and stops when the add overflows (the V flag), and
; I is counter + fudge.

        .globl w_do                     ; ( limit index -- ) called
w_do:   ldy mos8(f_lsp)
        cpy #LOOP_MAX
        bcs 9f
        iny
        sty mos8(f_lsp)
        lda 3,x
        eor #$80
        sta lp_fhi,y
        lda 2,x
        sta lp_flo,y
        sec
        lda 0,x
        sbc lp_flo,y
        sta lp_clo,y
        lda 1,x
        sbc lp_fhi,y
        sta lp_chi,y
        inx
        inx
        inx
        inx
        rts
9:      lda #ERR_LOOPS
        jmp f_abort

        .globl w_qdo                    ; ?DO: ( limit index -- ) Z set
w_qdo:  lda 0,x                         ; and nothing pushed if equal
        cmp 2,x
        bne w_do
        lda 1,x
        cmp 3,x
        bne w_do
        inx
        inx
        inx
        inx
        lda #0                          ; Z set: skip the loop
        rts

        .globl w_ploop                  ; +LOOP's step: ( n -- ), V set
w_ploop:                                ; when the loop is done
        ldy mos8(f_lsp)
        clc
        lda lp_clo,y
        adc 0,x
        sta lp_clo,y
        lda lp_chi,y
        adc 1,x
        sta lp_chi,y
        inx                             ; inx keeps V
        inx
        rts

        .globl w_i, w_i_end             ; I INLINE
w_i:    dex
        dex
        ldy mos8(f_lsp)
        clc
        lda lp_clo,y
        adc lp_flo,y
        sta 0,x
        lda lp_chi,y
        adc lp_fhi,y
        sta 1,x
        rts
w_i_end:

        .globl w_j, w_j_end             ; J INLINE
w_j:    dex
        dex
        ldy mos8(f_lsp)
        dey
        clc
        lda lp_clo,y
        adc lp_flo,y
        sta 0,x
        lda lp_chi,y
        adc lp_fhi,y
        sta 1,x
        rts
w_j_end:

        .globl w_unloop, w_unloop_end   ; UNLOOP INLINE
w_unloop:
        dec mos8(f_lsp)
        rts
w_unloop_end:

; ---- multiply and divide ---------------------------------------------

        .globl w_umstar                 ; UM* ( u1 u2 -- ud )
w_umstar:
        lda 0,x
        sta mos8(f_tmp)
        lda 1,x
        sta mos8(f_tmp+1)
        stz mos8(f_tmp+2)
        stz mos8(f_tmp+3)
        ldy #16
1:      lda mos8(f_tmp)
        and #1
        beq 2f
        clc
        lda mos8(f_tmp+2)
        adc 2,x
        sta mos8(f_tmp+2)
        lda mos8(f_tmp+3)
        adc 3,x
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
        sta 2,x
        lda mos8(f_tmp+1)
        sta 3,x
        lda mos8(f_tmp+2)
        sta 0,x
        lda mos8(f_tmp+3)
        sta 1,x
        rts

        .globl w_star                   ; *
w_star: jsr w_umstar
        inx
        inx
        rts

        .globl w_ummod                  ; UM/MOD ( ud u -- urem uquot )
w_ummod:
        lda 0,x
        ora 1,x
        bne 1f
        lda #ERR_DIV0
        jmp f_abort
1:      lda 4,x                         ; dividend low cell
        sta mos8(f_tmp)
        lda 5,x
        sta mos8(f_tmp+1)
        lda 2,x                         ; dividend high cell
        sta mos8(f_tmp+2)
        lda 3,x
        sta mos8(f_tmp+3)
        ldy #16
2:      asl mos8(f_tmp)
        rol mos8(f_tmp+1)
        rol mos8(f_tmp+2)
        rol mos8(f_tmp+3)
        bcs 3f                          ; a 17th bit: always subtract
        lda mos8(f_tmp+2)
        cmp 0,x
        lda mos8(f_tmp+3)
        sbc 1,x
        bcc 4f
3:      lda mos8(f_tmp+2)               ; carry is set here
        sbc 0,x
        sta mos8(f_tmp+2)
        lda mos8(f_tmp+3)
        sbc 1,x
        sta mos8(f_tmp+3)
        inc mos8(f_tmp)                 ; a 1 bit in the quotient
4:      dey
        bne 2b
        inx
        inx
        lda mos8(f_tmp+2)               ; remainder
        sta 2,x
        lda mos8(f_tmp+3)
        sta 3,x
        lda mos8(f_tmp)                 ; quotient
        sta 0,x
        lda mos8(f_tmp+1)
        sta 1,x
        rts

; /MOD ( n1 n2 -- rem quot ), symmetric: n1 made a double, then SM/REM.
        .globl w_slmod
w_slmod:
        lda 0,x                         ; ( n1 n2 ) -> ( n1 hi n2 )
        ldy 1,x
        dex
        dex
        sta 0,x
        sty 1,x
        lda #0                          ; hi: n1's sign
        ldy 5,x
        bpl 1f
        lda #$ff
1:      sta 2,x
        sta 3,x
        ; on into SM/REM

; SM/REM ( d n -- rem quot ), symmetric: the quotient rounds toward
; zero and the remainder has d's sign. |d| / |n| by UM/MOD, then the
; signs. ( d n ): n at 0,x, d's high cell at 2,x, its low cell at 4,x.
        .globl w_smrem
w_smrem:
        lda 1,x                         ; quotient sign: d xor n
        eor 3,x
        sta mos8(f_tmp+4)
        lda 3,x                         ; remainder sign: d
        sta mos8(f_tmp+5)
        lda 1,x                         ; |n|
        bpl 1f
        sec
        lda #0
        sbc 0,x
        sta 0,x
        lda #0
        sbc 1,x
        sta 1,x
1:      lda 3,x                         ; |d|
        bpl 2f
        sec
        lda #0
        sbc 4,x
        sta 4,x
        lda #0
        sbc 5,x
        sta 5,x
        lda #0
        sbc 2,x
        sta 2,x
        lda #0
        sbc 3,x
        sta 3,x
2:      jsr w_ummod
        lda mos8(f_tmp+4)
        bpl 3f
        sec
        lda #0
        sbc 0,x
        sta 0,x
        lda #0
        sbc 1,x
        sta 1,x
3:      lda mos8(f_tmp+5)
        bpl 4f
        sec
        lda #0
        sbc 2,x
        sta 2,x
        lda #0
        sbc 3,x
        sta 3,x
4:      rts

; FM/MOD ( d n -- rem quot ), floored: the quotient rounds down and the
; remainder has n's sign. SM/REM, then if the remainder isn't 0 and its
; sign isn't n's: quotient - 1, remainder + n.
        .globl w_fmmod
w_fmmod:
        lda 1,x                         ; n, kept on the 6502 stack
        pha
        lda 0,x
        pha
        jsr w_smrem
        pla
        sta mos8(f_tmp)
        pla
        sta mos8(f_tmp+1)
        lda 2,x                         ; remainder 0: done
        ora 3,x
        beq 1f
        lda 3,x                         ; signs equal: done
        eor mos8(f_tmp+1)
        bpl 1f
        lda 0,x                         ; quotient - 1
        bne 2f
        dec 1,x
2:      dec 0,x
        clc                             ; remainder + n
        lda 2,x
        adc mos8(f_tmp)
        sta 2,x
        lda 3,x
        adc mos8(f_tmp+1)
        sta 3,x
1:      rts

; M* ( n1 n2 -- d ): UM* on |n1| |n2|, then the sign of n1 xor n2.
        .globl w_mstar
w_mstar:
        lda 1,x
        eor 3,x
        pha                             ; the sign (UM* uses f_tmp..+3)
        lda 1,x
        bpl 1f
        sec
        lda #0
        sbc 0,x
        sta 0,x
        lda #0
        sbc 1,x
        sta 1,x
1:      lda 3,x
        bpl 2f
        sec
        lda #0
        sbc 2,x
        sta 2,x
        lda #0
        sbc 3,x
        sta 3,x
2:      jsr w_umstar                    ; ( lo hi ): hi at 0,x
        pla
        bpl 3f
        sec                             ; negate the double
        lda #0
        sbc 2,x
        sta 2,x
        lda #0
        sbc 3,x
        sta 3,x
        lda #0
        sbc 0,x
        sta 0,x
        lda #0
        sbc 1,x
        sta 1,x
3:      rts

; */MOD ( n1 n2 n3 -- rem quot ): n1 * n2 as a double (M*), then SM/REM
; by n3, so the product doesn't overflow. */ ( n1 n2 n3 -- quot ).
        .globl w_ssmod
w_ssmod:
        lda 1,x                         ; n3, kept on the 6502 stack
        pha
        lda 0,x
        pha
        inx
        inx
        jsr w_mstar
        dex
        dex
        pla
        sta 0,x
        pla
        sta 1,x
        jmp w_smrem

        .globl w_starslash
w_starslash:
        jsr w_ssmod
        lda 0,x                         ; NIP the remainder
        sta 2,x
        lda 1,x
        sta 3,x
        inx
        inx
        rts

        .globl w_slash                  ; /
w_slash:
        jsr w_slmod
        lda 0,x
        sta 2,x
        lda 1,x
        sta 3,x
        inx
        inx
        rts

        .globl w_mod                    ; MOD
w_mod:  jsr w_slmod
        inx
        inx
        rts

        .globl w_stod, w_stod_end       ; S>D ( n -- d ) INLINE
w_stod: ldy #0
        lda 1,x
        bpl 1f
        dey
1:      dex
        dex
        sty 0,x
        sty 1,x
        rts
w_stod_end:

        .globl w_max, w_max_end         ; MAX ( n1 n2 -- n ) INLINE
w_max:  lda 2,x                         ; n1 - n2, signed: N if n1 < n2
        cmp 0,x
        lda 3,x
        sbc 1,x
        bvc 1f
        eor #$80
1:      bpl 2f                          ; n1 >= n2: keep n1
        lda 0,x
        sta 2,x
        lda 1,x
        sta 3,x
2:      inx
        inx
        rts
w_max_end:

        .globl w_min, w_min_end         ; MIN ( n1 n2 -- n ) INLINE
w_min:  lda 2,x
        cmp 0,x
        lda 3,x
        sbc 1,x
        bvc 1f
        eor #$80
1:      bmi 2f                          ; n1 < n2: keep n1
        lda 0,x
        sta 2,x
        lda 1,x
        sta 3,x
2:      inx
        inx
        rts
w_min_end:

        .globl w_lshift, w_lshift_end   ; LSHIFT ( x u -- x ) INLINE
w_lshift:
        ldy 0,x                         ; u (16 or more gives 0)
        inx
        inx
        tya
        beq 2f
1:      asl 0,x
        rol 1,x
        dey
        bne 1b
2:      rts
w_lshift_end:

        .globl w_rshift, w_rshift_end   ; RSHIFT ( x u -- x ) INLINE
w_rshift:
        ldy 0,x
        inx
        inx
        tya
        beq 2f
1:      lsr 1,x
        ror 0,x
        dey
        bne 1b
2:      rts
w_rshift_end:

        .globl w_2swap, w_2swap_end     ; 2SWAP ( a b c d -- c d a b ) INLINE
w_2swap:
        lda 0,x
        ldy 4,x
        sta 4,x
        sty 0,x
        lda 1,x
        ldy 5,x
        sta 5,x
        sty 1,x
        lda 2,x
        ldy 6,x
        sta 6,x
        sty 2,x
        lda 3,x
        ldy 7,x
        sta 7,x
        sty 3,x
        rts
w_2swap_end:

        .globl w_2over, w_2over_end     ; 2OVER ( a b c d -- a b c d a b ) INLINE
w_2over:
        dex
        dex
        dex
        dex
        lda 8,x
        sta 0,x
        lda 9,x
        sta 1,x
        lda 10,x
        sta 2,x
        lda 11,x
        sta 3,x
        rts
w_2over_end:

        .globl w_cellplus, w_cellplus_end ; CELL+ INLINE
w_cellplus:
        clc
        lda 0,x
        adc #2
        sta 0,x
        bcc 1f
        inc 1,x
1:      rts
w_cellplus_end:

        .globl w_noop, w_noop_end       ; CHARS ALIGN ALIGNED: nothing INLINE
w_noop: rts
w_noop_end:

; ---- the Double-Number word set ---------------------------------------
; A double is two cells, the high one on top: ( lo hi ), so the high
; cell is at 0,x and the low at 2,x; a second double under it is at
; 4,x (high) and 6,x (low).

        .globl w_dplus, w_dplus_end     ; D+ ( d1 d2 -- d3 ) INLINE
w_dplus:
        clc
        lda 6,x
        adc 2,x
        sta 6,x
        lda 7,x
        adc 3,x
        sta 7,x
        lda 4,x
        adc 0,x
        sta 4,x
        lda 5,x
        adc 1,x
        sta 5,x
        inx
        inx
        inx
        inx
        rts
w_dplus_end:

        .globl w_dminus, w_dminus_end   ; D- ( d1 d2 -- d3 ) INLINE
w_dminus:
        sec
        lda 6,x
        sbc 2,x
        sta 6,x
        lda 7,x
        sbc 3,x
        sta 7,x
        lda 4,x
        sbc 0,x
        sta 4,x
        lda 5,x
        sbc 1,x
        sta 5,x
        inx
        inx
        inx
        inx
        rts
w_dminus_end:

        .globl w_dnegate, w_dnegate_end ; DNEGATE INLINE
w_dnegate:
        sec
        lda #0
        sbc 2,x
        sta 2,x
        lda #0
        sbc 3,x
        sta 3,x
        lda #0
        sbc 0,x
        sta 0,x
        lda #0
        sbc 1,x
        sta 1,x
        rts
w_dnegate_end:

        .globl w_dabs, w_dabs_end       ; DABS INLINE
w_dabs: lda 1,x
        bpl 1f
        sec
        lda #0
        sbc 2,x
        sta 2,x
        lda #0
        sbc 3,x
        sta 3,x
        lda #0
        sbc 0,x
        sta 0,x
        lda #0
        sbc 1,x
        sta 1,x
1:      rts
w_dabs_end:

        .globl w_d2star, w_d2star_end   ; D2* INLINE
w_d2star:
        asl 2,x
        rol 3,x
        rol 0,x
        rol 1,x
        rts
w_d2star_end:

        .globl w_d2slash, w_d2slash_end ; D2/ INLINE (arithmetic: keeps the sign)
w_d2slash:
        lda 1,x
        cmp #$80                        ; carry = the sign bit
        ror 1,x
        ror 0,x
        ror 3,x
        ror 2,x
        rts
w_d2slash_end:

        .globl w_d0lt, w_d0lt_end       ; D0< ( d -- flag ) INLINE
w_d0lt: ldy #0
        lda 1,x
        bpl 1f
        dey
1:      inx
        inx
        sty 0,x
        sty 1,x
        rts
w_d0lt_end:

        .globl w_d0eq, w_d0eq_end       ; D0= ( d -- flag ) INLINE
w_d0eq: ldy #0
        lda 0,x
        ora 1,x
        ora 2,x
        ora 3,x
        bne 1f
        dey
1:      inx
        inx
        sty 0,x
        sty 1,x
        rts
w_d0eq_end:

        .globl w_deq, w_deq_end         ; D= ( d1 d2 -- flag ) INLINE
w_deq:  ldy #0
        lda 0,x
        cmp 4,x
        bne 1f
        lda 1,x
        cmp 5,x
        bne 1f
        lda 2,x
        cmp 6,x
        bne 1f
        lda 3,x
        cmp 7,x
        bne 1f
        dey
1:      inx
        inx
        inx
        inx
        inx
        inx
        sty 0,x
        sty 1,x
        rts
w_deq_end:

        .globl w_dlt, w_dlt_end         ; D< ( d1 d2 -- flag ) INLINE, signed
w_dlt:  ldy #0                          ; first: LDY would set N
        sec                             ; d1 - d2, for the flags
        lda 6,x
        sbc 2,x
        lda 7,x
        sbc 3,x
        lda 4,x
        sbc 0,x
        lda 5,x
        sbc 1,x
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
        sty 0,x
        sty 1,x
        rts
w_dlt_end:

        .globl w_dult, w_dult_end       ; DU< ( ud1 ud2 -- flag ) INLINE
w_dult:
        sec                             ; d1 - d2, for the flags
        lda 6,x
        sbc 2,x
        lda 7,x
        sbc 3,x
        lda 4,x
        sbc 0,x
        lda 5,x
        sbc 1,x
        ldy #0
        bcs 1f                          ; no borrow: not less
        dey
1:      inx
        inx
        inx
        inx
        inx
        inx
        sty 0,x
        sty 1,x
        rts
w_dult_end:

        .globl w_dtos, w_dtos_end       ; D>S ( d -- n ) INLINE
w_dtos: inx
        inx
        rts
w_dtos_end:

; DMAX DMIN ( d1 d2 -- d ): d1 < d2 (signed) decides whether d2 is
; copied over d1
        .globl w_dmax, w_dmax_end       ; DMAX INLINE
w_dmax:
        sec                             ; d1 - d2, for the flags
        lda 6,x
        sbc 2,x
        lda 7,x
        sbc 3,x
        lda 4,x
        sbc 0,x
        lda 5,x
        sbc 1,x
        bvc 1f
        eor #$80
1:      bpl 2f                          ; d1 >= d2: keep d1
        lda 0,x
        sta 4,x
        lda 1,x
        sta 5,x
        lda 2,x
        sta 6,x
        lda 3,x
        sta 7,x
2:      inx
        inx
        inx
        inx
        rts
w_dmax_end:

        .globl w_dmin, w_dmin_end       ; DMIN INLINE
w_dmin:
        sec                             ; d1 - d2, for the flags
        lda 6,x
        sbc 2,x
        lda 7,x
        sbc 3,x
        lda 4,x
        sbc 0,x
        lda 5,x
        sbc 1,x
        bvc 1f
        eor #$80
1:      bmi 2f                          ; d1 < d2: keep d1
        lda 0,x
        sta 4,x
        lda 1,x
        sta 5,x
        lda 2,x
        sta 6,x
        lda 3,x
        sta 7,x
2:      inx
        inx
        inx
        inx
        rts
w_dmin_end:

        .globl w_2rot, w_2rot_end       ; 2ROT ( d1 d2 d3 -- d2 d3 d1 ) INLINE
w_2rot:
        lda 8,x
        ldy 4,x
        sty 8,x
        ldy 0,x
        sty 4,x
        sta 0,x
        lda 9,x
        ldy 5,x
        sty 9,x
        ldy 1,x
        sty 5,x
        sta 1,x
        lda 10,x
        ldy 6,x
        sty 10,x
        ldy 2,x
        sty 6,x
        sta 2,x
        lda 11,x
        ldy 7,x
        sty 11,x
        ldy 3,x
        sty 7,x
        sta 3,x
        rts
w_2rot_end:

        .globl w_slstring, w_slstring_end ; /STRING ( a u n -- a+n u-n ) INLINE
w_slstring:
        clc
        lda 4,x
        adc 0,x
        sta 4,x
        lda 5,x
        adc 1,x
        sta 5,x
        sec
        lda 2,x
        sbc 0,x
        sta 2,x
        lda 3,x
        sbc 1,x
        sta 3,x
        inx
        inx
        rts
w_slstring_end:

; ---- Facility, Programming-Tools ---------------------------------------

PLOT = $FFF0                            ; KERNAL: carry clear sets the cursor

        .globl w_atxy                   ; AT-XY ( col row -- )
w_atxy: ldy 2,x                         ; the column
        lda 0,x                         ; the row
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
        .globl w_ms
w_ms:   lda 0,x
        sta mos8(f_tmp)
        lda 1,x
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
5:      ldy #250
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
        .globl w_ntor, w_ntor_end       ; N>R ALWAYS INLINE
w_ntor: ldy 0,x
        sty mos8(f_tmp)
        inx
        inx
1:      cpy #0
        beq 2f
        lda 1,x
        pha
        lda 0,x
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
w_ntor_end:

        .globl w_nrfrom, w_nrfrom_end   ; NR> ALWAYS INLINE
w_nrfrom:
        pla                             ; n
        sta mos8(f_tmp)
        pla
        ldy mos8(f_tmp)
1:      cpy #0
        beq 2f
        dex
        dex
        pla
        sta 0,x
        pla
        sta 1,x
        dey
        bra 1b
2:      dex
        dex
        lda mos8(f_tmp)
        sta 0,x
        stz 1,x
        rts
w_nrfrom_end:

        .globl w_mplus, w_mplus_end     ; M+ ( d n -- d ) INLINE
w_mplus:
        clc
        lda 4,x
        adc 0,x
        sta 4,x
        lda 5,x
        adc 1,x
        sta 5,x
        ldy #0
        lda 1,x
        bpl 1f
        dey
1:      tya
        adc 2,x
        sta 2,x
        tya
        adc 3,x
        sta 3,x
        inx
        inx
        rts
w_mplus_end:

; ---- far memory: resident.s does the work (it maps the banks; this code
; runs in a bank) ------------------------------------------------------
        .globl w_ffetch, w_ffetch_end   ; F@ ( fa -- x ) INLINE
w_ffetch:
        jsr r_ffetch
        rts
w_ffetch_end:
        .globl w_fstore, w_fstore_end   ; F! ( x fa -- ) INLINE
w_fstore:
        jsr r_fstore
        rts
w_fstore_end:
        .globl w_fcfetch, w_fcfetch_end ; FC@ ( fa -- c ) INLINE
w_fcfetch:
        jsr r_fcfetch
        rts
w_fcfetch_end:
        .globl w_fcstore, w_fcstore_end ; FC! ( c fa -- ) INLINE
w_fcstore:
        jsr r_fcstore
        rts
w_fcstore_end:
        .globl w_fmove, w_fmove_end     ; FMOVE ( fa1 fa2 u -- ) INLINE
w_fmove:
        jsr r_fmove
        rts
w_fmove_end:
        .globl w_ffill, w_ffill_end     ; FFILL ( fa u c -- ) INLINE
w_ffill:
        jsr r_ffill
        rts
w_ffill_end:

; ---- the rest ----------------------------------------------------------

        .globl w_execute                ; EXECUTE ( xt -- )
w_execute:
        jmp r_execute

        .globl w_catch                  ; CATCH ( xt -- 0 | n ), resident.s
w_catch:
        jmp r_catch

        .globl w_emit                   ; EMIT ( c -- )
w_emit: lda 0,x                         ; (fcon.c f_putc: the console)
        inx
        inx
        phx
        jsr f_putc
        plx
        rts

        .globl k_end
k_end:
