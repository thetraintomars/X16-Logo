; raw_x16.s — hand-written heap and stack accessors for the X16 build.
;
; These are the hottest routines in the interpreter (about 60% of the
; instructions of a procedure call when compiled from C). Semantics match
; the C versions in core/heapraw.h, core/stack.h and core/heap.c, which the
; host build still uses, so the golden tests cover the logic.
;
; llvm-mos calling convention: a 16-bit argument arrives in A (low) and
; X (high); a second 16-bit argument in __rc2/__rc3; a 16-bit result is
; returned in A/X. __rc2-__rc19 and Y may be clobbered.
;
; Heap layout (heapraw.h): bank = heap_bank0 + (h >> 10); the byte of
; plane P is at $A000 + P*$400 + (h & $3FF). Planes: 0 tag, 1 extra,
; 2/3 a.lo/hi, 4/5 b, 6/7 c. With hi = h >> 8, the address high byte is
; base | (hi & 3), and base | 4 is the following plane.
;
; Stack layout (stack.h): bank = stack_bank0 + (i >> 12); low bytes at
; $A000 + (i & $FFF), high bytes $1000 higher.

RAM_BANK = $00

; ---- heap: map handle in A/X, leave pointer low byte in __rc4 ----------
; \base = high byte of the plane holding the low byte of the field
.macro HMAP base
        sta __rc4
        txa
        lsr
        lsr
        clc
        adc heap_bank0
        sta RAM_BANK
        txa
        and #3
        ora #\base
        sta __rc5
.endm

; read the 16-bit field whose low-byte plane starts at \base
.macro HREAD16 base
        HMAP \base
        lda (__rc4)
        tay
        lda __rc5
        ora #4
        sta __rc5
        lda (__rc4)
        tax
        tya
        rts
.endm

; ---- raw accessors (leave the heap bank mapped) ------------------------

        .section .text.hraw_a,"ax",@progbits
        .globl hraw_a
hraw_a:
        HREAD16 $A8

        .section .text.hraw_b,"ax",@progbits
        .globl hraw_b
hraw_b:
        HREAD16 $B0

        .section .text.hraw_c,"ax",@progbits
        .globl hraw_c
hraw_c:
        HREAD16 $B8

        .section .text.hraw_tag,"ax",@progbits
        .globl hraw_tag
hraw_tag:
        HMAP $A0
        lda (__rc4)
        and #$7F
        rts

        .section .text.hraw_extra,"ax",@progbits
        .globl hraw_extra
hraw_extra:
        HMAP $A4
        lda (__rc4)
        rts

; hraw_set_a(obj h /*A/X*/, obj v /*__rc2/__rc3*/)
        .section .text.hraw_set_a,"ax",@progbits
        .globl hraw_set_a
hraw_set_a:
        HMAP $A8
        lda __rc2
        sta (__rc4)
        lda __rc5
        ora #4
        sta __rc5
        lda __rc3
        sta (__rc4)
        rts

; ---- public accessors (restore the caller's RAM bank) ------------------

.macro HREAD16_SAFE base
        ldy RAM_BANK
        phy
        HMAP \base
        lda (__rc4)
        tay
        lda __rc5
        ora #4
        sta __rc5
        lda (__rc4)
        tax
        pla
        sta RAM_BANK
        tya
        rts
.endm

        .section .text.node_a,"ax",@progbits
        .globl node_a
node_a:
        HREAD16_SAFE $A8

        .section .text.node_b,"ax",@progbits
        .globl node_b
node_b:
        HREAD16_SAFE $B0

        .section .text.node_c,"ax",@progbits
        .globl node_c
node_c:
        HREAD16_SAFE $B8

        .section .text.node_tag,"ax",@progbits
        .globl node_tag
node_tag:
        ldy RAM_BANK
        phy
        HMAP $A0
        pla
        tay
        lda (__rc4)
        sty RAM_BANK
        and #$7F
        rts

        .section .text.node_extra,"ax",@progbits
        .globl node_extra
node_extra:
        ldy RAM_BANK
        phy
        HMAP $A4
        pla
        tay
        lda (__rc4)
        sty RAM_BANK
        rts

; ---- evaluator stack ---------------------------------------------------

; map entry index in A/X: pointer to its low byte in __rc4/__rc5
.macro SMAP
        sta __rc4
        txa
        lsr
        lsr
        lsr
        lsr
        clc
        adc stack_bank0
        sta RAM_BANK
        txa
        and #$0F
        ora #$A0
        sta __rc5
.endm

; obj sraw_get(uint16_t i)
        .section .text.sraw_get,"ax",@progbits
        .globl sraw_get
sraw_get:
        SMAP
        lda (__rc4)
        tay
        lda __rc5
        ora #$10
        sta __rc5
        lda (__rc4)
        tax
        tya
        rts

; void sraw_set(uint16_t i /*A/X*/, obj v /*__rc2/__rc3*/)
        .section .text.sraw_set,"ax",@progbits
        .globl sraw_set
sraw_set:
        SMAP
        lda __rc2
        sta (__rc4)
        lda __rc5
        ora #$10
        sta __rc5
        lda __rc3
        sta (__rc4)
        rts

; ---- low-RAM stack window (see core/stack.h) ----------------------------
; Entries sbase..stack_sp-1 are in the 256-slot ring swin_lo/swin_hi, entry
; i in slot i & 255; entries below sbase are in banked RAM.

STACK_WIN = 240                 ; must match STACK_WIN in core/stack.h
STACK_SPILL = 120

; obj sw_get(uint16_t i /*A/X*/)
        .section .text.sw_get,"ax",@progbits
        .globl sw_get
sw_get:
        cpx sbase+1
        bne 1f
        cmp sbase
1:      bcc 2f                  ; i < sbase: banked
        tay
        lda swin_hi,y
        tax
        lda swin_lo,y
        rts
2:      jmp sraw_get

; void sw_set(uint16_t i /*A/X*/, obj v /*__rc2/__rc3*/)
        .section .text.sw_set,"ax",@progbits
        .globl sw_set
sw_set:
        cpx sbase+1
        bne 1f
        cmp sbase
1:      bcc 2f
        tay
        lda __rc2
        sta swin_lo,y
        lda __rc3
        sta swin_hi,y
        rts
2:      jmp sraw_set

; void sw_push(obj v /*A/X*/)
        .section .text.sw_push,"ax",@progbits
        .globl sw_push
sw_push:
        ldy stack_sp+1
        cpy #$40                ; STACK_MAX = $4000
        bcs 9f
        pha
        lda stack_sp
        sec
        sbc sbase               ; sp - sbase <= STACK_WIN < 256
        cmp #STACK_WIN
        bne 2f
        phx                     ; window full (stack_spill clobbers A/X/Y)
        jsr stack_spill
        plx
2:      ldy stack_sp
        pla
        sta swin_lo,y
        txa
        sta swin_hi,y
        inc stack_sp
        bne 1f
        inc stack_sp+1
1:      rts
9:      jmp stack_overflow

; obj sw_pop(void)
        .section .text.sw_pop,"ax",@progbits
        .globl sw_pop
sw_pop:
        lda stack_sp
        cmp sbase
        bne 1f
        lda stack_sp+1
        cmp sbase+1
        bne 1f
        jsr stack_refill        ; window empty
1:      lda stack_sp
        bne 2f
        dec stack_sp+1
2:      dec stack_sp
        ldy stack_sp
        lda swin_hi,y
        tax
        lda swin_lo,y
        rts

; Map banked stack entry (__rc4 = low byte, __rc6 = high byte): selects
; its bank and sets __rc4/__rc5 to the address of its low byte.
.macro SMAP2
        lda __rc6
        lsr
        lsr
        lsr
        lsr
        clc
        adc stack_bank0
        sta RAM_BANK
        lda __rc6
        and #$0F
        ora #$A0
        sta __rc5
.endm

; void stack_spill(void): write entries sbase .. sbase+STACK_SPILL-1 from
; the ring to banked RAM, then sbase += STACK_SPILL. Leaves a stack bank
; mapped. Clobbers A, X, __rc4-__rc6.
        .section .text.stack_spill,"ax",@progbits
        .globl stack_spill
stack_spill:
        lda sbase
        sta __rc4
        lda sbase+1
        sta __rc6
        ldx #STACK_SPILL
1:      SMAP2
        ldy __rc4               ; ring slot = low byte of the index
        lda swin_lo,y
        sta (__rc4)
        lda __rc5
        ora #$10
        sta __rc5
        lda swin_hi,y
        sta (__rc4)
        inc __rc4
        bne 2f
        inc __rc6
2:      dex
        bne 1b
        clc
        lda sbase
        adc #STACK_SPILL
        sta sbase
        bcc 3f
        inc sbase+1
3:      rts

; void stack_refill(void): with sp == sbase > 0, move sbase down by
; k = min(sbase, STACK_SPILL) and read those k entries back into the ring.
        .section .text.stack_refill,"ax",@progbits
        .globl stack_refill
stack_refill:
        ldx #STACK_SPILL
        lda sbase+1
        bne 1f
        lda sbase
        cmp #STACK_SPILL
        bcs 1f
        tax                     ; sbase < STACK_SPILL: take them all
1:      stx __rc7               ; k
        sec
        lda sbase
        sbc __rc7
        sta sbase
        sta __rc4
        lda sbase+1
        sbc #0
        sta sbase+1
        sta __rc6
2:      SMAP2
        ldy __rc4
        lda (__rc4)
        sta swin_lo,y
        lda __rc5
        ora #$10
        sta __rc5
        lda (__rc4)
        sta swin_hi,y
        inc __rc4
        bne 3f
        inc __rc6
3:      dex
        bne 2b
        rts
