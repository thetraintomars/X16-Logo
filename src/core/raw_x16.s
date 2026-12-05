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
; returned in A/X. __rc2-__rc19 and Y may be clobbered. (__rcN are the
; compiler's "imaginary registers": fixed zero-page bytes.)
;
; Heap layout (heapraw.h): bank = heap_bank0 + (h >> 10); the byte of
; plane P is at $A000 + P*$400 + (h & $3FF). Planes: 0 tag, 1 extra,
; 2/3 a.lo/hi, 4/5 b, 6/7 c. With hi = h >> 8, the address high byte is
; base | (hi & 3), and base | 4 is the following plane.
;
; Stack layout (stack.h): bank = stack_bank0 + (i >> 12); low bytes at
; $A000 + (i & $FFF), high bytes $1000 higher.
;
; Reading a field therefore takes: pick the bank, build a pointer in zero
; page (__rc4 = low byte, __rc5 = high byte), read through it with the
; 65C02's (zp) indirect mode, then bump the high byte to reach the
; plane with the field's high byte and read again.

RAM_BANK = $00                  ; writing here selects the bank at $A000

; ---- heap: map a handle -------------------------------------------------
; HMAP base: handle h in A (low) / X (high). Selects h's heap bank and
; points __rc4/__rc5 at h's byte in the plane whose page is `base`
; ($A0 tag, $A4 extra, $A8 a.lo, $B0 b.lo, $B8 c.lo).
; Clobbers A; keeps X.
.macro HMAP base
        sta mos8(__rc4)         ; pointer low byte = h & $FF (same in every plane)
        txa                     ; A = h >> 8
        lsr                     ; A = h >> 10: which 1024-node bank
        lsr
        clc
        adc mos8(heap_bank0)    ; + first heap bank
        sta RAM_BANK            ; map it in at $A000
        txa
        and #3                  ; (h >> 8) & 3: page within the 1 KB plane
        ora #\base              ; + plane start ($A0..$BC, low 2 bits free)
        sta mos8(__rc5)         ; pointer high byte
.endm

; HREAD16 base: return the 16-bit field (low byte in plane `base`, high
; byte in the next plane) of handle A/X, in A/X. Leaves the heap bank
; mapped. Clobbers Y.
.macro HREAD16 base
        HMAP \base
        lda (mos8(__rc4))       ; low byte
        tay                     ; keep it in Y
        lda mos8(__rc5)
        ora #4                  ; next plane is $400 higher: page + 4
        sta mos8(__rc5)
        lda (mos8(__rc4))       ; high byte
        tax                     ; result high -> X
        tya                     ; result low  -> A
        rts
.endm

; ---- raw accessors (leave the heap bank mapped) ------------------------
; For resident code that restores the bank itself (eval.c, heap.c).

; obj hraw_a(obj h): field a of node h
        .section .text.hraw_a,"ax",@progbits
        .globl hraw_a
hraw_a:
        HREAD16 $A8

; obj hraw_b(obj h): field b (the cdr of a list cell)
        .section .text.hraw_b,"ax",@progbits
        .globl hraw_b
hraw_b:
        HREAD16 $B0

; obj hraw_c(obj h): field c
        .section .text.hraw_c,"ax",@progbits
        .globl hraw_c
hraw_c:
        HREAD16 $B8

; uint8_t hraw_tag(obj h): node type, in A (bit 7 is the GC mark: masked off)
        .section .text.hraw_tag,"ax",@progbits
        .globl hraw_tag
hraw_tag:
        HMAP $A0
        lda (mos8(__rc4))
        and #$7F                ; drop the mark bit
        rts

; uint8_t hraw_extra(obj h): the node's extra byte, in A
        .section .text.hraw_extra,"ax",@progbits
        .globl hraw_extra
hraw_extra:
        HMAP $A4
        lda (mos8(__rc4))
        rts

; void hraw_set_a(obj h /*A/X*/, obj v /*__rc2/__rc3*/): field a of h = v
        .section .text.hraw_set_a,"ax",@progbits
        .globl hraw_set_a
hraw_set_a:
        HMAP $A8
        lda mos8(__rc2)         ; v low byte
        sta (mos8(__rc4))
        lda mos8(__rc5)
        ora #4                  ; next plane: a.hi
        sta mos8(__rc5)
        lda mos8(__rc3)         ; v high byte
        sta (mos8(__rc4))
        rts

; ---- public accessors (restore the caller's RAM bank) ------------------
; node_a/b/c/tag/extra may be called from banked code: the caller's own
; code is in the window, so its bank must be back before returning.

; HREAD16_SAFE base: as HREAD16, but saves RAM_BANK on the hardware stack
; and restores it before returning. Clobbers Y.
.macro HREAD16_SAFE base
        ldy RAM_BANK            ; caller's bank
        phy                     ; save it on the hardware stack
        HMAP \base
        lda (mos8(__rc4))       ; low byte
        tay
        lda mos8(__rc5)
        ora #4                  ; next plane: high byte
        sta mos8(__rc5)
        lda (mos8(__rc4))
        tax                     ; result high -> X
        pla
        sta RAM_BANK            ; caller's bank back
        tya                     ; result low -> A
        rts
.endm

; obj node_a(obj h)
        .section .text.node_a,"ax",@progbits
        .globl node_a
node_a:
        HREAD16_SAFE $A8

; obj node_b(obj h)
        .section .text.node_b,"ax",@progbits
        .globl node_b
node_b:
        HREAD16_SAFE $B0

; obj node_c(obj h)
        .section .text.node_c,"ax",@progbits
        .globl node_c
node_c:
        HREAD16_SAFE $B8

; uint8_t node_tag(obj h)
        .section .text.node_tag,"ax",@progbits
        .globl node_tag
node_tag:
        ldy RAM_BANK            ; save the caller's bank
        phy
        HMAP $A0
        pla                     ; caller's bank -> Y (HMAP needed A)
        tay
        lda (mos8(__rc4))       ; read the tag while the heap bank is mapped
        sty RAM_BANK            ; then restore the caller's bank
        and #$7F                ; drop the GC mark bit
        rts

; uint8_t node_extra(obj h)
        .section .text.node_extra,"ax",@progbits
        .globl node_extra
node_extra:
        ldy RAM_BANK            ; save the caller's bank
        phy
        HMAP $A4
        pla
        tay
        lda (mos8(__rc4))
        sty RAM_BANK            ; restore the caller's bank
        rts

; ---- evaluator stack ---------------------------------------------------

; SMAP: entry index i in A (low) / X (high). Selects i's stack bank and
; points __rc4/__rc5 at its low byte. Clobbers A.
.macro SMAP
        sta mos8(__rc4)         ; pointer low byte = i & $FF
        txa
        lsr                     ; A = i >> 12: 4096 entries per bank
        lsr
        lsr
        lsr
        clc
        adc mos8(stack_bank0)   ; + first stack bank
        sta RAM_BANK
        txa
        and #$0F                ; (i >> 8) & $0F: page within the bank
        ora #$A0                ; + $A000 (low bytes are in $A000-$AFFF)
        sta mos8(__rc5)
.endm

; obj sraw_get(uint16_t i): stack entry i, in A/X. Leaves the bank mapped.
        .section .text.sraw_get,"ax",@progbits
        .globl sraw_get
sraw_get:
        SMAP
        lda (mos8(__rc4))       ; low byte
        tay
        lda mos8(__rc5)
        ora #$10                ; high bytes are $1000 higher: page + $10
        sta mos8(__rc5)
        lda (mos8(__rc4))       ; high byte
        tax
        tya
        rts

; void sraw_set(uint16_t i /*A/X*/, obj v /*__rc2/__rc3*/): entry i = v
        .section .text.sraw_set,"ax",@progbits
        .globl sraw_set
sraw_set:
        SMAP
        lda mos8(__rc2)         ; v low byte
        sta (mos8(__rc4))
        lda mos8(__rc5)
        ora #$10                ; high-byte half of the bank
        sta mos8(__rc5)
        lda mos8(__rc3)         ; v high byte
        sta (mos8(__rc4))
        rts

; void sraw_push(obj v /*A/X*/): stack[sp++] = v; "Stack overflow" error
; when full. Ends by jumping into sraw_set (a tail call: its rts returns
; to our caller).
        .section .text.sraw_push,"ax",@progbits
        .globl sraw_push
sraw_push:
        ldy mos8(stack_sp+1)
        cpy #$7F                ; sp >= STACK_MAX ($7F00)?
        bcs 1f                  ;   yes: overflow
        sta mos8(__rc2)         ; v becomes sraw_set's second argument
        stx mos8(__rc3)
        lda mos8(stack_sp)      ; index = sp (first argument, A/X)
        ldx mos8(stack_sp+1)
        inc mos8(stack_sp)      ; sp++ (16-bit)
        bne 2f
        inc mos8(stack_sp+1)
2:      jmp sraw_set            ; store v at the old sp
1:      jmp stack_overflow      ; C function; does not return (longjmp)

; obj sraw_pop(void): return stack[--sp]
        .section .text.sraw_pop,"ax",@progbits
        .globl sraw_pop
sraw_pop:
        lda mos8(stack_sp)      ; sp-- (16-bit): borrow from the high
        bne 1f                  ; byte when the low byte is 0
        dec mos8(stack_sp+1)
1:      dec mos8(stack_sp)
        lda mos8(stack_sp)      ; index = new sp
        ldx mos8(stack_sp+1)
        jmp sraw_get            ; tail call: returns the entry in A/X
