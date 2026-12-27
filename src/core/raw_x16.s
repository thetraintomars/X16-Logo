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
; Heap layout (heapraw.h): bank = heap_banks[h >> 10]; the byte of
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
; Clobbers A and Y; keeps X.
.macro HMAP base
        sta mos8(__rc4)         ; pointer low byte = h & $FF (same in every plane)
        txa                     ; A = h >> 8
        lsr                     ; A = h >> 10: which 1024-node bank
        lsr
        tay
        lda heap_banks,y        ; its RAM bank (heap.c)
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
; The bank and page depend only on i's high byte, and nearly every access
; is near sp, so they are cached for the last high byte (smap_hi, stack.c):
; a hit is 7 instructions where working them out is 14.
.macro SMAP
        sta mos8(__rc4)         ; pointer low byte = i & $FF
        cpx mos8(smap_hi)
        beq 8f
        jsr smap_fill           ; another 256 entries: work them out
8:      lda mos8(smap_bank)
        sta RAM_BANK
        lda mos8(smap_page)
        sta mos8(__rc5)
.endm

; smap_fill: SMAP's cache for index high byte X (A is clobbered).
        .section .text.smap_fill,"ax",@progbits
smap_fill:
        stx mos8(smap_hi)
        txa
        lsr                     ; A = i >> 12: 4096 entries per bank
        lsr
        lsr
        lsr
        clc
        adc mos8(stack_bank0)   ; + first stack bank
        sta mos8(smap_bank)
        txa
        and #$0F                ; (i >> 8) & $0F: page within the bank
        ora #$A0                ; + $A000 (low bytes are in $A000-$AFFF)
        sta mos8(smap_page)
        rts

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


; ---- frame fields and runs of pushes ------------------------------------
PUSHBUF = $0494                 ; memmap.h: pushbuf, 6 entries

; obj stack_field(uint8_t i /*A*/): entry sp - 1 - i, restoring the
; caller's RAM bank (loops.c and friends read their frames with it; in C
; it was sget's wrapper around sraw_get plus the index arithmetic).
; Writes are rarer and use sset.
        .section .text.stack_field,"ax",@progbits
        .globl stack_field
stack_field:
        eor #$FF                ; sp - 1 - i = sp + ~i (~i: negative)
        clc
        adc mos8(stack_sp)
        tay
        lda mos8(stack_sp+1)
        adc #$FF
        tax
        lda RAM_BANK
        sta mos8(__rc7)         ; the caller's bank
        tya
        SMAP
        lda (mos8(__rc4))       ; low byte
        tay
        lda mos8(__rc5)
        ora #$10                ; high bytes are $1000 higher
        sta mos8(__rc5)
        lda (mos8(__rc4))
        tax
        tya
        ldy mos8(__rc7)
        sty RAM_BANK
        rts

; void stack_pushv(uint8_t n /*A*/): push PUSHBUF[0..n-1], first one
; deepest. One call for a procedure frame's six entries instead of six
; sraw_push calls. The run is mapped once and stored through (zp),y,
; unless it crosses into the next 256 entries (one time in ~40): then
; entry by entry, each mapped on its own.
        .section .text.stack_pushv,"ax",@progbits
        .globl stack_pushv
stack_pushv:
        sta mos8(__rc8)         ; n
        clc
        adc mos8(stack_sp)
        sta mos8(__rc9)         ; low byte of sp + n
        lda mos8(stack_sp+1)
        adc #0
        cmp #$7F                ; sp + n > STACK_MAX ($7F00)?
        bcc 1f
        bne 9f
        ldy mos8(__rc9)
        bne 9f
1:      sta mos8(__rc10)        ; high byte of sp + n
        cmp mos8(stack_sp+1)
        beq 2f                  ; same 256 entries: one mapping
        lda mos8(__rc9)
        bne 5f                  ; crosses into the next: one by one
2:      lda mos8(stack_sp)      ; map entry sp
        ldx mos8(stack_sp+1)
        SMAP
        lda mos8(__rc4)
        sta mos8(__rc6)         ; __rc6/7 -> its high byte
        lda mos8(__rc5)
        ora #$10
        sta mos8(__rc7)
        ldx #0
        ldy #0
3:      lda PUSHBUF,x
        sta (mos8(__rc4)),y
        lda PUSHBUF+1,x
        sta (mos8(__rc6)),y
        inx
        inx
        iny
        cpy mos8(__rc8)
        bne 3b
        lda mos8(__rc9)         ; sp += n
        sta mos8(stack_sp)
        lda mos8(__rc10)
        sta mos8(stack_sp+1)
        rts
5:      ldy #0                  ; one by one: sraw_push's work for each
6:      lda PUSHBUF+1,y
        tax
        lda PUSHBUF,y
        phy
        jsr sraw_push
        ply
        iny
        iny
        dec mos8(__rc8)
        bne 6b
        rts
9:      jmp stack_overflow

; ---- heap: sweep one bank (heap.c sweep_bank) -----------------------------
; void heap_sweep_bank(uint8_t k /* A */): the collector's sweep of heap
; bank k, the 1024 nodes k*1024 .. k*1024+1023 (bank 0: from FIRST_NODE,
; 3). A marked node (tag bit 7) is unmarked; any other becomes T_FREE (0)
; with its a field pointing at the free list so far, and is pushed on it.
; Highest handle first, so the list comes out in handle order: exactly
; the C version in heap.c (the host build's; LOGO_GC_CHECK compares it
; with the simple sweep). The free list and count go in and out through
; freelist and nfree (heap.c) and are kept in zero page meanwhile.
;
; Why assembly: one bank mapping for 1024 nodes, and each node reached
; with Y through pointers to its page of the tag, a.lo and a.hi planes;
; through hraw_map (or this loop in C) the sweep was ~85% of a
; collection, ~80 instructions a node (Step 9b profile).
;
; Leaves heap bank k mapped (gc_collect restores the caller's). Uses
; __rc2-__rc13 and X, Y.
TAG   = __rc2                   ; [2] -> this page of the tag plane
ALO   = __rc4                   ; [2] -> ... of the a.lo plane
AHI   = __rc6                   ; [2] -> ... of the a.hi plane
HBASE = __rc8                   ; k*4: handle high byte of page 0
HPAGE = __rc9                   ; handle high byte of this page
STOP  = __rc10                  ; one below the last index in this page
                                ; ($FF for 0, or 2 for FIRST_NODE)
FL    = __rc11                  ; [2] the free list so far
NFREE = __rc13                  ; low byte of the count; the high byte
                                ; is counted in nfree+1 directly
        .section .text.heap_sweep_bank,"ax",@progbits
        .globl heap_sweep_bank
heap_sweep_bank:
        tax                     ; k
        lda heap_banks,x
        sta RAM_BANK            ; map heap bank k
        txa
        asl
        asl
        sta mos8(HBASE)         ; handle high byte = k*4 + page
        stz mos8(TAG)           ; every page pointer starts at offset 0
        stz mos8(ALO)
        stz mos8(AHI)
        lda freelist
        sta mos8(FL)
        lda freelist+1
        sta mos8(FL+1)
        lda nfree
        sta mos8(NFREE)
        ldx #3                  ; pages 3, 2, 1, 0 of the 1 KB planes
sw_page:
        txa
        ora #$A0                ; plane 0 (tag): $A000 + page*256
        sta mos8(TAG+1)
        txa
        ora #$A8                ; plane 2 (a.lo): $A800 + page*256
        sta mos8(ALO+1)
        ora #$AC                ; plane 3 (a.hi): $AC00 + page*256
        sta mos8(AHI+1)
        txa
        ora mos8(HBASE)
        sta mos8(HPAGE)
        lda #$FF                ; down to index 0 (stop when Y wraps to
        sta mos8(STOP)          ; $FF), but in bank 0's first page stop
        txa                     ; at FIRST_NODE (after 3: Y = 2): nodes
        ora mos8(HBASE)         ; 0-2 are NIL, UNBOUND and NOVALUE
        bne 1f
        lda #2
        sta mos8(STOP)
1:      ldy #$FF
sw_node:
        lda (mos8(TAG)),y
        bmi sw_marked
        lda #0                  ; T_FREE
        sta (mos8(TAG)),y
        lda mos8(FL)            ; a = the free list so far
        sta (mos8(ALO)),y
        lda mos8(FL+1)
        sta (mos8(AHI)),y
        sty mos8(FL)            ; the list starts here now: handle
        lda mos8(HPAGE)         ; HPAGE:Y
        sta mos8(FL+1)
        inc mos8(NFREE)         ; ++count
        beq sw_carry
sw_next:
        dey                     ; the next node down, until Y reaches
        cpy mos8(STOP)          ; STOP (each path has its own copy of
        bne sw_node             ; this, saving a branch)
        bra 2f
sw_carry:
        inc nfree+1          ; the count's high byte
        bra sw_next
sw_marked:
        and #$7F                ; unmark
        sta (mos8(TAG)),y
        dey
        cpy mos8(STOP)
        bne sw_node
2:      dex
        bpl sw_page
        lda mos8(FL)
        sta freelist
        lda mos8(FL+1)
        sta freelist+1
        lda mos8(NFREE)
        sta nfree
        rts

; ==== the collector's mark (heap.c: push_mark, trace_fields, drain) =========
;
; Marking finds every node reachable from the roots and sets bit 7 of its
; tag. heap.c's C versions of these three routines are the specification
; (the host build runs them); these must mark exactly the same set of
; nodes. In outline:
;
;   push_mark(h):    if h is a node not yet marked, mark it; if its tag
;                    has handle fields (gc_trace_mask[tag] != 0), push it
;                    on the mark stack (or, if that is full, set gc_movf
;                    and let heap.c's finish_overflow find it later).
;   trace_fields(h): push_mark each handle field of h (a, b, c: the mask's
;                    bits 0, 1, 2).
;   drain():         pop and trace_fields until the mark stack is empty.
;
; Why assembly: after the sweep (heap_sweep_bank above), marking was
; about half of a collection, and it grows with the data a program keeps
; (a game's lists and words). In C each node took ~75 instructions, most
; of them mapping the node's bank again for every field read.
;
; Zero page used (all caller-saved, so C callers expect them clobbered):
;   __rc4/__rc5   pointer to the node's byte in the plane being read
;   __rc6..__rc11 the three fields a, b, c read by trace_fields
;   __rc12        trace_fields' mask, shifted right as fields are done
;   __rc13        the node's page within its bank's planes (0-3)
; heap_push_mark uses only A, X, Y and __rc4/__rc5, so trace_fields can
; keep its fields in __rc6-__rc13 across calls to it.

MK_PTR  = __rc4                 ; [2] -> the node's byte in a plane
MK_A    = __rc6                 ; [2] field a (handle)
MK_B    = __rc8                 ; [2] field b
MK_C    = __rc10                ; [2] field c
MK_MASK = __rc12                ; which fields hold handles (bits 0-2)
MK_PAGE = __rc13                ; (h >> 8) & 3: page within each plane
MSTK    = 64                    ; heap.c MSTK: the mark stack's size
FIRST_NODE = 3                  ; obj.h: handles 0-2 are NIL, UNBOUND,
                                ; NOVALUE, never marked or swept

; ---- pm_core: the start of push_mark --------------------------------------
; If h (A = low, X = high) is a node not yet marked: map its bank, point
; MK_PTR at its tag, mark it, and return its gc_trace_mask in A (Z clear
; if it has handle fields to follow). Otherwise A = 0, Z set. X is kept.
; Shared by heap_push_mark (which pushes the node) and tf_chase (which
; follows it at once).
        .section .text.heap_push_mark,"ax",@progbits
pm_core:
        ; -- is h a node at all? (heap.c is_heap_ptr) --
        cpx #$80                ; bit 15 set: an immediate small integer
        bcs pm_zero             ; (IS_FIX), not a node
        cpx #0                  ; high byte 0: is the low byte at least
        bne 1f                  ; FIRST_NODE? (0-2 are fixed specials)
        cmp #FIRST_NODE
        bcc pm_zero
1:      cpx mos8(heap_n+1)      ; h < heap_n? Compare high bytes first:
        bcc pm_node             ;   lower: a node
        bne pm_zero             ;   higher: not one (a corrupt handle)
        cmp mos8(heap_n)        ;   equal: compare the low bytes
        bcs pm_zero
pm_node:
        ; -- map h's bank; point MK_PTR at its tag (plane 0) --
        sta mos8(MK_PTR)        ; low byte: h & $FF, the same in every plane
        txa                     ; bank = heap_banks[h >> 10]
        lsr
        lsr
        tay
        lda heap_banks,y
        sta RAM_BANK
        txa                     ; page = (h >> 8) & 3, in plane 0 ($A000)
        and #3
        ora #$A0
        sta mos8(MK_PTR+1)
        ; -- mark it, unless it is marked already --
        lda (mos8(MK_PTR))      ; the tag
        bmi pm_zero             ; bit 7: marked, and followed (or to be)
        tay                     ; Y = the tag, to look up its mask
        ora #$80
        sta (mos8(MK_PTR))      ; marked
        lda gc_trace_mask,y     ; any handle fields to follow? (Z if not)
        rts
pm_zero:
        lda #0
        rts

; ---- void heap_push_mark(obj h /* A = low, X = high */) -------------------
; Mark h if it is an unmarked node, and push it if it has handle fields
; (or, the mark stack full, set gc_movf for heap.c's finish_overflow).
; Leaves h's heap bank mapped (gc_collect restores the caller's bank).
; Clobbers A, Y, __rc4 and __rc5; X (the handle's high byte) is kept.
        .globl heap_push_mark
heap_push_mark:
        jsr pm_core
        beq pm_ret              ; nothing to follow
        ldy mos8(gc_msp)
        cpy #MSTK
        bcs pm_full
        lda mos8(MK_PTR)        ; the handle's low byte (kept in MK_PTR)
        sta gc_mstk_lo,y
        txa                     ; and its high byte (still in X)
        sta gc_mstk_hi,y
        iny
        sty mos8(gc_msp)
pm_ret: rts
pm_full:
        lda #1                  ; no room: marked but not followed;
        sta gc_movf             ; finish_overflow (heap.c) rescans
        rts

; ---- void heap_trace_fields(obj h /* A = low, X = high */) ---------------
; push_mark each of h's handle fields, but follow the last one at once
; (tf_chase) instead of pushing it: a list's rest, the field most nodes
; lead on by, never goes through the mark stack, and its bank is mapped
; already (2026-12-27: ~107 instructions a list node before). Only the
; fields the mask names are read, all before any is followed: following
; maps other banks, and h's would be lost. A field that is a small
; integer (bit 15) isn't a node and is skipped without a call. The nodes
; marked are exactly the C version's (heap.c); only the order differs.
        .section .text.heap_trace_fields,"ax",@progbits
        .globl heap_trace_fields
heap_trace_fields:
        ; -- map h's bank and point MK_PTR at its tag (as push_mark) --
        sta mos8(MK_PTR)
        txa
        lsr
        lsr
        tay
        lda heap_banks,y
        sta RAM_BANK
        txa
        and #3
        ora #$A0                ; plane 0: the tag
        sta mos8(MK_PTR+1)
        lda (mos8(MK_PTR))
        and #$7F                ; without the mark bit
        tay
        lda gc_trace_mask,y
        bne tf_go               ; A = the mask, the node's bank mapped,
        rts                     ; MK_PTR at its tag; none: done (only
                                ; pushed nodes get here, but
                                ; finish_overflow checks too)
tf_go:
        sta mos8(MK_MASK)
        lda mos8(MK_PTR+1)
        and #3
        sta mos8(MK_PAGE)
        ; -- read the fields the mask names: each a low byte in one
        ; plane and a high byte in the next; planes are $400 apart, so
        ; the pointer's high byte is MK_PAGE | plane start --
        lda #1
        bit mos8(MK_MASK)
        beq 1f
        lda mos8(MK_PAGE)
        ora #$A8                ; plane 2: a.lo
        sta mos8(MK_PTR+1)
        lda (mos8(MK_PTR))
        sta mos8(MK_A)
        lda mos8(MK_PAGE)
        ora #$AC                ; plane 3: a.hi
        sta mos8(MK_PTR+1)
        lda (mos8(MK_PTR))
        sta mos8(MK_A+1)
1:      lda #2
        bit mos8(MK_MASK)
        beq 2f
        lda mos8(MK_PAGE)
        ora #$B0                ; plane 4: b.lo
        sta mos8(MK_PTR+1)
        lda (mos8(MK_PTR))
        sta mos8(MK_B)
        lda mos8(MK_PAGE)
        ora #$B4                ; plane 5: b.hi
        sta mos8(MK_PTR+1)
        lda (mos8(MK_PTR))
        sta mos8(MK_B+1)
2:      lda #4
        bit mos8(MK_MASK)
        beq 3f
        lda mos8(MK_PAGE)
        ora #$B8                ; plane 6: c.lo
        sta mos8(MK_PTR+1)
        lda (mos8(MK_PTR))
        sta mos8(MK_C)
        lda mos8(MK_PAGE)
        ora #$BC                ; plane 7: c.hi
        sta mos8(MK_PTR+1)
        lda (mos8(MK_PTR))
        sta mos8(MK_C+1)
3:      ; -- a, then b, then c (the mask shifted right, each bit into
        ; carry); the last one the mask names is chased, not pushed --
        lsr mos8(MK_MASK)
        bcc 4f
        lda mos8(MK_A)
        ldx mos8(MK_A+1)
        bmi 4f                  ; a small integer: nothing to mark
        ldy mos8(MK_MASK)
        bne 6f
        jmp tf_chase            ; a is the last field: follow it now
6:      jsr heap_push_mark
4:      lsr mos8(MK_MASK)
        bcc 5f
        lda mos8(MK_B)
        ldx mos8(MK_B+1)
        bmi 5f
        ldy mos8(MK_MASK)
        beq tf_chase            ; b the last (a list's rest)
        jsr heap_push_mark
5:      lsr mos8(MK_MASK)
        bcc tf_ret
        lda mos8(MK_C)
        ldx mos8(MK_C+1)
        bmi tf_ret
        ; c is always the last: fall through
tf_chase:
        ; -- push_mark without the push: mark the field's node and, if
        ; it has fields of its own, trace it here (its bank mapped) --
        jsr pm_core
        beq tf_ret
        jmp tf_go               ; (too far for a branch)
tf_ret: rts

; ---- void heap_drain(void) --------------------------------------------------
; Pop nodes off the mark stack and trace their fields until it is empty.
; Tracing pushes more, so this loop does the whole depth-first walk; the
; stack never holds more than MSTK (push_mark overflows to gc_movf).
        .section .text.heap_drain,"ax",@progbits
        .globl heap_drain
heap_drain:
1:      ldy mos8(gc_msp)        ; empty?
        beq 2f
        dey                     ; pop: --gc_msp
        sty mos8(gc_msp)
        lda gc_mstk_lo,y        ; the handle, to A/X
        ldx gc_mstk_hi,y
        jsr heap_trace_fields
        bra 1b
2:      rts

; ---- void stack_pargs(uint8_t n /* A */) ---------------------------------
; Copy the top n evaluator-stack entries, stack[sp-n] .. stack[sp-1], to
; pargs[0] .. pargs[n-1]: a call's inputs, once all are collected
; (eval.c machine, label `apply`). sp is not changed (the caller pops).
; In C this was a loop calling sraw_get per input, ~600 instructions a
; call of the game-step profile (Step 9b); here the index and the
; pargs offset stay in zero page and each entry costs one SMAP.
; Each entry is mapped on its own (SMAP), so the run may cross from one
; 4096-entry stack bank into the next. Leaves a stack bank mapped (as
; sraw_get does). Uses __rc4-__rc9, A, X, Y.
SP_IDX  = __rc6                 ; [2] the stack index being copied
SP_LEFT = __rc8                 ; entries still to copy
SP_OFF  = __rc9                 ; byte offset into pargs (2 per entry)
        .section .text.stack_pargs,"ax",@progbits
        .globl stack_pargs
stack_pargs:
        sta mos8(SP_LEFT)
        beq 2f                  ; no inputs: nothing to copy
        sec                     ; the first index: sp - n (16-bit)
        lda mos8(stack_sp)
        sbc mos8(SP_LEFT)
        sta mos8(SP_IDX)
        lda mos8(stack_sp+1)
        sbc #0
        sta mos8(SP_IDX+1)
        stz mos8(SP_OFF)
1:      lda mos8(SP_IDX)        ; map the entry: SMAP takes the index in
        ldx mos8(SP_IDX+1)      ; A/X and points __rc4/__rc5 at its
        SMAP                    ; low byte
        ldy mos8(SP_OFF)
        lda (mos8(__rc4))       ; low byte -> pargs[i]
        sta pargs,y
        lda mos8(__rc5)         ; high bytes are $1000 higher
        ora #$10
        sta mos8(__rc5)
        lda (mos8(__rc4))       ; high byte -> pargs[i] + 1
        sta pargs+1,y
        iny                     ; next pargs slot
        iny
        sty mos8(SP_OFF)
        inc mos8(SP_IDX)        ; next stack entry (16-bit)
        bne 3f
        inc mos8(SP_IDX+1)
3:      dec mos8(SP_LEFT)
        bne 1b
2:      rts

; ---- allocation ---------------------------------------------------------
; obj node_new(uint8_t tag /*A*/, obj a /*X lo, __rc2 hi*/,
;              obj b /*__rc3/__rc4*/, obj c /*__rc5/__rc6*/)
; obj cons(obj a /*A/X*/, obj d /*__rc2/__rc3*/) = node_new(T_CONS, a, d, NIL)
;
; The common case: more than RESERVE (64) nodes free, so no collection:
; take the first free node (its a field links the free list) and fill
; in its eight planes. About 200 cycles, where the C version (heap.c,
; the host's) took 700: half the time of building a list.
; Otherwise heap.c's node_alloc_low collects first (or stops with "Out
; of space"), with the handles in nn_roots so the collector keeps them.
; Restores the caller's RAM bank.
T_CONS  = 2                     ; obj.h (heap.c checks it)
RESERVE = 64                    ; heap.c's

        .section .text.cons,"ax",@progbits
        .globl cons
cons:
        ldy mos8(__rc3)         ; b = d
        sty mos8(__rc4)
        ldy mos8(__rc2)
        sty mos8(__rc3)
        stx mos8(__rc2)         ; a.hi
        tax                     ; a.lo
        stz mos8(__rc5)         ; c = NIL
        stz mos8(__rc6)
        lda #T_CONS
        ; fall through

        .globl node_new
node_new:
        ldy nfree+1
        bne 1f
        ldy nfree
        cpy #RESERVE+1
        bcs 1f
        pha                     ; tag
        stx nn_roots            ; a, b, c where the collector sees them
        ldy mos8(__rc2)
        sty nn_roots+1
        ldy mos8(__rc3)
        sty nn_roots+2
        ldy mos8(__rc4)
        sty nn_roots+3
        ldy mos8(__rc5)
        sty nn_roots+4
        ldy mos8(__rc6)
        sty nn_roots+5
        jsr node_alloc_low      ; collects (nodes don't move)
        ldx nn_roots            ; the arguments back
        ldy nn_roots+1
        sty mos8(__rc2)
        ldy nn_roots+2
        sty mos8(__rc3)
        ldy nn_roots+3
        sty mos8(__rc4)
        ldy nn_roots+4
        sty mos8(__rc5)
        ldy nn_roots+5
        sty mos8(__rc6)
        ldy #5
3:      lda #0
        sta nn_roots,y
        dey
        bpl 3b
        pla
1:
        sta mos8(__rc7)         ; tag
        stx mos8(__rc8)         ; a.lo
        ldy RAM_BANK            ; caller's bank
        phy
        lda freelist            ; h = the first free node
        sta mos8(__rc10)        ; pointer low (the same in every plane)
        sta mos8(__rc12)        ; h.lo, the result
        ldx freelist+1
        stx mos8(__rc13)        ; h.hi
        txa
        lsr
        lsr
        tay
        lda heap_banks,y
        sta RAM_BANK            ; h's bank
        txa
        and #3
        ora #$A8                ; plane 2: a.lo, the next free node's low byte
        sta mos8(__rc11)
        lda (mos8(__rc10))
        sta freelist
        lda mos8(__rc8)
        sta (mos8(__rc10))      ; a.lo
        lda mos8(__rc11)
        ora #4                  ; plane 3 ($AC): a.hi
        sta mos8(__rc11)
        lda (mos8(__rc10))
        sta freelist+1          ; freelist = the old a field
        lda mos8(__rc2)
        sta (mos8(__rc10))      ; a.hi
        lda mos8(__rc11)
        and #$A3                ; plane 0 ($A0): tag
        sta mos8(__rc11)
        lda mos8(__rc7)
        sta (mos8(__rc10))
        lda mos8(__rc11)
        ora #4                  ; plane 1 ($A4): extra
        sta mos8(__rc11)
        lda #0
        sta (mos8(__rc10))
        lda mos8(__rc11)
        eor #$14                ; $A4 -> $B0, plane 4: b.lo
        sta mos8(__rc11)
        lda mos8(__rc3)
        sta (mos8(__rc10))
        lda mos8(__rc11)
        ora #4                  ; plane 5 ($B4): b.hi
        sta mos8(__rc11)
        lda mos8(__rc4)
        sta (mos8(__rc10))
        lda mos8(__rc11)
        eor #$0C                ; $B4 -> $B8, plane 6: c.lo
        sta mos8(__rc11)
        lda mos8(__rc5)
        sta (mos8(__rc10))
        lda mos8(__rc11)
        ora #4                  ; plane 7 ($BC): c.hi
        sta mos8(__rc11)
        lda mos8(__rc6)
        sta (mos8(__rc10))
        lda nfree               ; --nfree
        bne 2f
        dec nfree+1
2:      dec nfree
        pla
        sta RAM_BANK            ; caller's bank back
        lda mos8(__rc12)
        ldx mos8(__rc13)
        rts
