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
V_REWRITE   = $01               ; hal.h: write the volume next frame
mb_n        = $04A5             ; the song's notes (songirq.s, song.h)
mb          = $04A6
sg_fade     = $04E6             ; FADE (songirq.s): the song's notes this much quieter
YM_REG      = $9F40
YM_DATA     = $9F41             ; status when read: bit 7 busy
MB_SIZE     = 64                ; songirq.s
KIT_V       = 24                ; song.h: the kit's notes
KIT_SLOTS   = 10                ; hal.h
KIT_MAPS    = 12
KIT_CHANNELS = 6
KIT_REC     = 28                ; a slot's bytes (x16/voices.c kit_data)
kit_pool    = $04E7             ; song.h: the kit's FM channels

        .section .bank22.text.voiceirq,"ax",@progbits
        .globl voice_task
voice_task:
        lda mt_waitonly         ; test builds: only while WAIT (or TONE)
        beq 1f                  ; waits, as the motion task (motion.s),
        lda mt_inwait           ; so a test's levels don't depend on
        bne 1f                  ; timing, and agree with the host's
9:      rts
1:      lda mb_n                ; the song's notes (songirq.s), first
        beq 2f
        jsr events
2:      lda sg_fade             ; the fade changed: the song's FM notes
        cmp f_last
        beq 3f
        jsr fm_fade
3:      lda v_on
        beq 9b                  ; no note yet: nothing to do
        phy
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
        bit v_song,x            ; (a song's note: less the fade)
        bpl 2f
        sec
        sbc sg_fade
        bcs 2f
        lda #0
2:      ora v_pan,x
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

; events: start or let go of the notes in the mailbox (mb_n bytes in mb,
; 4 a note: song.h), the song player's and song.c's, and empty it. A
; PSG note takes the voice's envelope (t_*, voice_shape) as voice_start
; does, an FM one is held until let go. The 4th byte, d, makes the note
; quieter than the voice's volume (2026-12-23, a step's own volume): a
; PSG note's peak and sustain are d lower (the volume register counts
; in steps of loudness, so lower is quieter by the same at any level);
; an FM note's carriers get d more attenuation, written here (voices.c
; fm_*: the ROM can't be called from the interrupt), as the ROM's own
; attenuation adds. Uses A and X; keeps Y.
events:
        phy
        jsr vera_save
        inc k_frame             ; (the kit: which channels this frame hit)
        ldy #0
eloop:  cpy mb_n
        bcc 1f
        jmp edone
1:      lda mb,y
        bpl edisp
        jmp erel
edisp:  cmp #NVOICES
        bcc 2f
        cmp #KIT_V
        bne 3f
        jmp ekit
3:      jmp efm
2:      tax                     ; a PSG note: its envelope ...
        lda mb+3,y
        sta e_d
        lda t_peak,x            ; peak - d, not below 0
        sec
        sbc e_d
        bcs 1f
        lda #0
1:      sta v_peak,x
        lda t_sus,x             ; sustain - d
        sec
        sbc e_d
        bcs 1f
        lda #0
1:      sta v_sus,x
        lda t_ar_lo,x
        sta v_ar_lo,x
        lda t_ar_hi,x
        sta v_ar_hi,x
        lda t_dr_lo,x
        sta v_dr_lo,x
        lda t_dr_hi,x
        sta v_dr_hi,x
        lda t_rr_lo,x
        sta v_rr_lo,x
        lda t_rr_hi,x
        sta v_rr_hi,x
        stz v_tk_lo,x           ; held until let go
        stz v_tk_hi,x
        stz v_lvl_lo,x
        stz v_lvl_hi,x
        lda #V_REWRITE          ; the volume: written by the steps below
        sta v_last,x
        lda #$80                ; the song's
        sta v_song,x
        lda #1
        sta v_phase,x
        sta v_on
        txa                     ; ... and its registers, $1F9C0 + 4x
        asl
        asl
        clc
        adc #$C0
        sta VERA_ADDR_L
        lda #$F9
        sta VERA_ADDR_M
        lda #$11                ; bit 16, increment 1
        sta VERA_ADDR_H
        lda mb+1,y              ; frequency
        sta VERA_DATA0
        lda mb+2,y
        sta VERA_DATA0
        lda #0                  ; silent until its first step
        sta VERA_DATA0
        lda v_wave,x
        sta VERA_DATA0
        jmp enext
erel:   and #$7F                ; let go
        cmp #NVOICES
        bcc 3f
        cmp #KIT_V
        bne erfm
        jmp ekrel
erfm:   jmp efmrel
3:
        tax
        lda mb+3,y              ; d $FF: cut, silent at once (FADE's end)
        cmp #$FF
        bne 4f
        stz v_phase,x
        stz v_lvl_hi,x
        stz v_lvl_lo,x
        bra 3f
4:      lda v_phase,x           ; sounding, not releasing yet?
        beq 3f
        cmp #4
        bcs 3f
        lda #4
        sta v_phase,x
        stz v_tk_lo,x
        stz v_tk_hi,x
3:      jmp enext
efm:    sec                     ; an FM note on channel A - 16
        sbc #NVOICES
        sta e_ch
        tax
        lda #2                  ; held
        sta fv_state,x
        lda fm_att,x            ; its attenuation: the voice's + d
        cmp #$7F                ; (silent stays silent; at most 63 + 62)
        beq 4f
        clc
        adc mb+3,y
4:      sta fm_na,x
        lda #$80                ; the song's
        sta fm_song,x
        lda fm_na,x
        jsr fm_set
        lda e_ch                ; key code
        clc
        adc #$28
        tax
        lda mb+1,y
        jsr fv_put
        lda e_ch                ; key fraction
        clc
        adc #$30
        tax
        lda mb+2,y
        and #$FC
        jsr fv_put
        lda e_ch                ; off, then on with all four operators
        ldx #$08
        jsr fv_put
        lda e_ch
        ora #$78
        ldx #$08
        jsr fv_put
        bra enext
efmrel: sec
        sbc #NVOICES
        sta e_ch
        tax
        stz fv_state,x
        lda e_ch
        ldx #$08
        jsr fv_put
enext:  iny
        iny
        iny
        iny
        jmp eloop
edone:  stz mb_n
        jsr vera_restore
        ply
        rts

; ekit: a kit note (song.h): drum mb+1,y, d mb+3,y. A drum SETDRUM gave
; a voice becomes that voice's note, and is done again (edisp). Else it
; is the ROM's FM drum (copied into a slot, kit_sg/kit_data): on the kit
; channel that has it loaded, else loaded first onto the next one that
; this frame hasn't hit (from k_rr, round). Uses A and X; keeps Y.
ekit:   lda mb+1,y
        sta k_g
        ldx #KIT_MAPS-1
1:      lda kit_mg,x
        cmp k_g
        beq ekmap
        dex
        bpl 1b
        ldx #KIT_SLOTS-1
2:      lda kit_sg,x
        cmp k_g
        beq 3f
        dex
        bpl 2b
        jmp enext               ; not copied: nothing
3:      stx k_s
        ldx #KIT_CHANNELS-1     ; loaded on a kit channel already?
4:      lda kbits,x
        and kit_pool
        beq 5f
        lda kit_ch,x
        cmp k_s
        bne 5f
        jmp ekplay
5:      dex
        bpl 4b
        lda #KIT_CHANNELS
        sta k_n
        ldx k_rr
6:      inx
        cpx #KIT_CHANNELS
        bcc 7f
        ldx #0
7:      lda kbits,x
        and kit_pool
        beq 8f
        lda kit_st,x
        cmp k_frame
        bne ekload
8:      dec k_n
        bne 6b
        jmp enext               ; every one hit this frame
ekmap:  lda kit_mv,x            ; SETDRUM's: that voice's note
        sta mb,y
        lda kit_mlo,x
        sta mb+1,y
        lda kit_mhi,x
        sta mb+2,y
        lda mb,y
        jmp edisp

; the slot's drum onto channel X: its registers from kit_data (x16/
; voices.c's order: $20, $38, then $40-$F8 by 8; then KC and KF, at the
; note), the TL ones kept in fm_base for fm_set, which writes them
ekload: stx k_rr
        stx e_ch
        lda k_s
        sta kit_ch,x
        lda kbits,x
        ora kit_dirty
        sta kit_dirty
        jsr kptr
        phy
        ldy #0
kloop:  jsr kget
        sta k_v
        cpy #0
        bne 1f
        and #7                  ; $20: its carriers by the connection
        tax
        lda kcar,x
        ldx e_ch
        sta fm_car,x
        lda k_v
        ora #$C0                ; both speakers
        ldx #$20
        bra kput
1:      cpy #1
        bne 2f
        lda #0                  ; $38: no wobble
        ldx #$38
        bra kput
2:      tya                     ; $40 + 8 (y - 2)
        sec
        sbc #2
        asl
        asl
        asl
        clc
        adc #$40
        cmp #$60
        bcc 3f
        cmp #$80
        bcs 3f
        lda e_ch                ; a TL: fm_base[4 ch + y - 6]
        asl
        asl
        sta k_t
        tya
        clc
        adc k_t
        sec
        sbc #6
        tax
        lda k_v
        and #$7F
        sta fm_base,x
        bra 5f
3:      tax
        lda k_v
kput:   pha                     ; register X + the channel
        txa
        clc
        adc e_ch
        tax
        pla
        jsr fv_put
5:      iny
        cpy #26
        bcc kloop
        ply
        ldx e_ch
        lda #$FF                ; for fm_set to write the carriers
        sta fm_cur,x
        ; (on to ekplay)

; the drum on kit channel X: d's attenuation (and the fade's), then its
; key code and fraction, off and on
ekplay: stx e_ch
        lda k_frame
        sta kit_st,x
        lda #2                  ; held
        sta fv_state,x
        lda mb+3,y
        sta fm_na,x
        lda #$80                ; the song's
        sta fm_song,x
        lda fm_na,x
        jsr fm_set
        jsr kptr
        phy
        ldy #26
        jsr kget
        sta k_v
        iny
        jsr kget
        and #$FC
        sta k_t
        ply
        lda e_ch                ; key code
        clc
        adc #$28
        tax
        lda k_v
        jsr fv_put
        lda e_ch                ; key fraction
        clc
        adc #$30
        tax
        lda k_t
        jsr fv_put
        lda e_ch                ; off, then on with all four operators
        ldx #$08
        jsr fv_put
        lda e_ch
        ora #$78
        ldx #$08
        jsr fv_put
        jmp enext

; ekrel: let go of the kit (once a frame, for its tracks): its FM
; channels sounding, and SETDRUM's voices, through more notes in the
; mailbox (with this one's d: $FF cuts). Uses A and X; keeps Y.
ekrel:  lda k_frame
        cmp k_rel
        beq 9f
        sta k_rel
        lda mb+3,y
        sta k_v
        ldx #KIT_CHANNELS-1
1:      lda kit_ch,x
        cmp #$FF
        beq 2f
        lda fv_state,x
        beq 2f
        stz fv_state,x
        txa                     ; key off
        phx
        ldx #$08
        jsr fv_put
        plx
2:      dex
        bpl 1b
        ldx #KIT_MAPS-1
3:      lda kit_mg,x
        beq 5f
        phy
        ldy mb_n
        cpy #MB_SIZE
        bcs 4f
        lda kit_mv,x
        ora #$80
        sta mb,y
        lda #0
        sta mb+1,y
        sta mb+2,y
        lda k_v
        sta mb+3,y
        tya
        clc
        adc #4
        sta mb_n
4:      ply
5:      dex
        bpl 3b
9:      jmp enext

; kptr: kget's address at slot k_s's data, kit_data + 28 k_s. Keeps Y;
; X = e_ch after.
kptr:   lda #<kit_data
        sta kld+1
        lda #>kit_data
        sta kld+2
        ldx k_s
1:      dex
        bmi 2f
        clc
        lda kld+1
        adc #KIT_REC
        sta kld+1
        bcc 1b
        inc kld+2
        bra 1b
2:      ldx e_ch
        rts

; kget: the slot's byte Y (address written by kptr: this code is in RAM)
kget:
kld:    lda $FFFF,y
        rts

kbits:  .byte 1, 2, 4, 8, 16, 32
kcar:   .byte 8, 8, 8, 8, 12, 14, 14, 15   ; carriers by connection (voices.c levels)

; fm_fade: the fade is now A: the song's FM notes sounding get it.
; Uses A and X; keeps Y.
fm_fade:
        sta f_last
        ldx #NFM-1
1:      bit fm_song,x
        bpl 2f
        lda fv_state,x
        beq 2f
        lda fm_na,x
        jsr fm_set
2:      dex
        bpl 1b
        rts

; fm_set: FM channel X's note attenuation A (0 loud .. $7F silent): with
; the fade if it is the song's, into its carriers' TL registers (each
; the instrument's own level + it, at most $7F), if not there already.
; Keeps X and Y.
fm_set:
        cmp #$7F
        beq 1f
        bit fm_song,x
        bpl 1f
        clc
        adc sg_fade
        bpl 1f
        lda #$7F
1:      cmp fm_cur,x
        beq 9f
        sta fm_cur,x
        sta e_d
        lda fm_car,x
        sta e_car
        phx
        phy
        txa                     ; fm_base's 4 bytes, ch * 4 ...
        asl
        asl
        tay
        txa                     ; ... and the TL registers, $60 + ch, + 8 each
        clc
        adc #$60
        tax
5:      lsr e_car               ; a carrier: its own level + attenuation
        bcc 7f
        lda fm_base,y
        clc
        adc e_d
        bpl 8f
        lda #$7F
8:      jsr fv_put
7:      iny
        txa
        clc
        adc #8
        tax
        cmp #$80
        bcc 5b
        ply
        plx
9:      rts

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

        .section .bank22.data.voiceirq,"aw",@progbits
e_ch:   .byte 0
e_d:    .byte 0                 ; the note's d; for FM, then its attenuation
e_car:  .byte 0                 ; carriers left to write
f_last: .byte 0                 ; sg_fade as fm_fade last saw it
k_g:    .byte 0                 ; the kit's: the drum
k_s:    .byte 0                 ; its slot
k_n:    .byte 0                 ; channels left to try
k_rr:   .byte 0                 ; the channel loaded last
k_frame: .byte 0                ; counts the frames with notes
k_rel:  .byte 0                 ; k_frame at the kit's last let go
k_v:    .byte 0
k_t:    .byte 0
kit_st: .fill KIT_CHANNELS, 1, 0   ; k_frame when each was hit
