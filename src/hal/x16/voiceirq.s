; voiceirq.s — the sound engine's 60 Hz task (code bank 22): steps every
; PSG voice's envelope and note length once a frame, and writes a
; voice's volume register when it changes. vsync.s's vs_irq calls
; voice_task with bank 22 mapped, interrupts off, after the bank 11
; tasks; the rules for tasks are in vsync.s. The state is voices.c's
; (v_* arrays, in this bank): see there and hal.h.
;
; Then the FM voices (voices.c fv_*): each timed note is counted down,
; and let go (key off, written to the YM2151 here) when it ends.
;
; Uses A and X; saves Y (Y says whether VERA has been saved yet: it is
; saved only if a volume register has to be written).

VERA_ADDR_L = $9F20
VERA_ADDR_M = $9F21
VERA_ADDR_H = $9F22
VERA_DATA0  = $9F23
NVOICES     = 16                ; hal.h VOICES
NFM         = 8                 ; hal.h FM_VOICES
YM_REG      = $9F40
YM_DATA     = $9F41             ; status when read: bit 7 busy

        .section .bank22.text.voiceirq,"ax",@progbits
        .globl voice_task
voice_task:
        lda v_on
        beq 9f                  ; no note yet: nothing to do
        lda mt_waitonly         ; test builds: only while WAIT (or TONE)
        beq 1f                  ; waits, as the motion task (motion.s),
        lda mt_inwait           ; so a test's levels don't depend on
        bne 1f                  ; timing, and agree with the host's
9:      rts
1:      phy
        ldy #0                  ; VERA not saved yet
        ldx #NVOICES-1
vloop:  lda v_phase,x
        bne active
        lda v_last,x            ; free: silent already?
        bne 2f
        jmp vnext
2:
        lda #0
        jmp vwrite
active: lda v_tk_lo,x           ; a length to count down?
        ora v_tk_hi,x
        beq phases              ; held
        lda v_tk_lo,x           ; tk -= 1 (16-bit)
        bne 1f
        dec v_tk_hi,x
1:      dec v_tk_lo,x
        lda v_tk_lo,x
        ora v_tk_hi,x
        bne phases
        lda #4                  ; the note is over: release
        sta v_phase,x
phases: lda v_phase,x
        cmp #1
        beq attack
        cmp #2
        beq decay
        cmp #4
        beq release
        jmp vout                ; sustain: hold the level
attack: clc                     ; level += attack rate
        lda v_lvl_lo,x
        adc v_ar_lo,x
        sta v_lvl_lo,x
        lda v_lvl_hi,x
        adc v_ar_hi,x
        sta v_lvl_hi,x
        cmp v_peak,x
        bcc vout                ; below the peak still
        lda v_peak,x            ; at the peak: decay next
        sta v_lvl_hi,x
        stz v_lvl_lo,x
        lda #2
        sta v_phase,x
        jmp vout
decay:  sec                     ; level -= decay rate
        lda v_lvl_lo,x
        sbc v_dr_lo,x
        sta v_lvl_lo,x
        lda v_lvl_hi,x
        sbc v_dr_hi,x
        sta v_lvl_hi,x
        bcc atsus               ; below 0
        cmp v_sus,x
        bcs vout                ; not below the sustain level yet
atsus:  lda v_sus,x             ; hold at the sustain level
        sta v_lvl_hi,x
        stz v_lvl_lo,x
        lda #3
        sta v_phase,x
        jmp vout
release:
        sec                     ; level -= release rate
        lda v_lvl_lo,x
        sbc v_rr_lo,x
        sta v_lvl_lo,x
        lda v_lvl_hi,x
        sbc v_rr_hi,x
        sta v_lvl_hi,x
        bcc relend              ; below 0
        ora v_lvl_lo,x
        bne vout
relend: stz v_lvl_hi,x          ; silent: the voice is free
        stz v_lvl_lo,x
        stz v_phase,x
        lda #0
        jmp vwrite
vout:   lda v_lvl_hi,x          ; speakers + volume
        ora v_pan,x
vwrite: cmp v_last,x            ; A: the volume register's new value
        beq vnext
        sta v_last,x
        cpy #0
        bne 1f
        jsr vera_save           ; once, for the first write (uses A)
        ldy #1
1:      txa                     ; voice x's register 2: $1F9C2 + 4x
        asl
        asl
        clc
        adc #$C2
        sta VERA_ADDR_L
        lda #$F9
        sta VERA_ADDR_M
        lda #$01                ; bit 16, no increment
        sta VERA_ADDR_H
        lda v_last,x
        sta VERA_DATA0
vnext:  dex
        bmi 2f
        jmp vloop
2:
        cpy #0
        beq 1f
        jsr vera_restore
1:      ply
        ldx #NFM-1              ; the FM voices' lengths
floop:  lda fv_state,x
        cmp #1
        bne fnext               ; free or held
        lda fv_tl,x             ; ticks -= 1 (16-bit)
        bne 1f
        dec fv_th,x
1:      dec fv_tl,x
        lda fv_tl,x
        ora fv_th,x
        bne fnext
        stz fv_state,x          ; over: let go
        phx
        txa
        ldx #$08                ; key off, channel x
        jsr fv_put
        plx
fnext:  dex
        bpl floop
        rts

; void fv_put(uint8_t data /*A*/, uint8_t reg /*X*/): write a YM2151
; register once the chip isn't busy (from C with interrupts off, too)
        .globl fv_put
fv_put:
1:      bit YM_DATA
        bmi 1b
        stx YM_REG
        nop                     ; a moment between the two
        nop
        nop
        sta YM_DATA
        rts
