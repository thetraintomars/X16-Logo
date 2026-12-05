; raw_x16.s — hand-written heap and stack accessors for the X16 build.
;
; These are the hottest routines in the interpreter (about 60% of the
; instructions of a procedure call when compiled from C). Semantics match
; the C versions in core/heapraw.h, core/stack.h and core/heap.c, which the
; host build still uses, so the golden tests cover the logic.
;
; Zero-page operands are written mos8(...) so the assembler uses the
; 2-byte zero-page forms (the linker rejects them if a symbol is not in
; zero page).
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
        sta mos8(__rc4)
        txa
        lsr
        lsr
        clc
        adc mos8(heap_bank0)
        sta RAM_BANK
        txa
        and #3
        ora #\base
        sta mos8(__rc5)
.endm

; read the 16-bit field whose low-byte plane starts at \base
.macro HREAD16 base
        HMAP \base
        lda (mos8(__rc4))
        tay
        lda mos8(__rc5)
        ora #4
        sta mos8(__rc5)
        lda (mos8(__rc4))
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
        lda (mos8(__rc4))
        and #$7F
        rts

        .section .text.hraw_extra,"ax",@progbits
        .globl hraw_extra
hraw_extra:
        HMAP $A4
        lda (mos8(__rc4))
        rts

; hraw_set_a(obj h /*A/X*/, obj v /*__rc2/__rc3*/)
        .section .text.hraw_set_a,"ax",@progbits
        .globl hraw_set_a
hraw_set_a:
        HMAP $A8
        lda mos8(__rc2)
        sta (mos8(__rc4))
        lda mos8(__rc5)
        ora #4
        sta mos8(__rc5)
        lda mos8(__rc3)
        sta (mos8(__rc4))
        rts

; ---- public accessors (restore the caller's RAM bank) ------------------

.macro HREAD16_SAFE base
        ldy RAM_BANK
        phy
        HMAP \base
        lda (mos8(__rc4))
        tay
        lda mos8(__rc5)
        ora #4
        sta mos8(__rc5)
        lda (mos8(__rc4))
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
        lda (mos8(__rc4))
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
        lda (mos8(__rc4))
        sty RAM_BANK
        rts

; ---- evaluator stack ---------------------------------------------------

; map entry index in A/X: pointer to its low byte in __rc4/__rc5
.macro SMAP
        sta mos8(__rc4)
        txa
        lsr
        lsr
        lsr
        lsr
        clc
        adc mos8(stack_bank0)
        sta RAM_BANK
        txa
        and #$0F
        ora #$A0
        sta mos8(__rc5)
.endm

; obj sraw_get(uint16_t i)
        .section .text.sraw_get,"ax",@progbits
        .globl sraw_get
sraw_get:
        SMAP
        lda (mos8(__rc4))
        tay
        lda mos8(__rc5)
        ora #$10
        sta mos8(__rc5)
        lda (mos8(__rc4))
        tax
        tya
        rts

; void sraw_set(uint16_t i /*A/X*/, obj v /*__rc2/__rc3*/)
        .section .text.sraw_set,"ax",@progbits
        .globl sraw_set
sraw_set:
        SMAP
        lda mos8(__rc2)
        sta (mos8(__rc4))
        lda mos8(__rc5)
        ora #$10
        sta mos8(__rc5)
        lda mos8(__rc3)
        sta (mos8(__rc4))
        rts

; void sraw_push(obj v /*A/X*/)
        .section .text.sraw_push,"ax",@progbits
        .globl sraw_push
sraw_push:
        ldy mos8(stack_sp+1)
        cpy #$7F                ; STACK_MAX = $7F00
        bcs 1f
        sta mos8(__rc2)
        stx mos8(__rc3)
        lda mos8(stack_sp)
        ldx mos8(stack_sp+1)
        inc mos8(stack_sp)
        bne 2f
        inc mos8(stack_sp+1)
2:      jmp sraw_set
1:      jmp stack_overflow

; obj sraw_pop(void)
        .section .text.sraw_pop,"ax",@progbits
        .globl sraw_pop
sraw_pop:
        lda mos8(stack_sp)
        bne 1f
        dec mos8(stack_sp+1)
1:      dec mos8(stack_sp)
        lda mos8(stack_sp)
        ldx mos8(stack_sp+1)
        jmp sraw_get
