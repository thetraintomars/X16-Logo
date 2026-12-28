; voiceirq.s — X16 Logo's part of the voices' 60 Hz task (code bank
; 22, BANK_VOICES): the song's notes and the drum kit. vsync's vs_tasks
; (vstasks.s) calls voice_task with bank 22 mapped, interrupts off, after
; the song player (songirq.s, bank 23) has put this frame's notes in the
; mailbox; the rules for tasks are in x16-kit/vsync. voice_task plays
; them, then runs x16-kit's own voice tasks, which step the PSG voices'
; envelopes (psgv_task, x16-kit/psg) and time the FM voices' notes
; (fmv_task, x16-kit/fm); their state is the kit's, in this bank too
; (src/psg_config.h, src/fm_config.h).
;
; Uses A and X; keeps Y.

NVOICES     = 16                ; psg.h VOICES
mb_n        = $04A5             ; the song's notes (songirq.s, song.h)
mb          = $04A6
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
        rts
1:      lda mb_n                ; the song's notes (songirq.s), first
        beq 2f
        jsr events
2:      jsr psgv_task           ; x16-kit/psg: the PSG voices
        jmp fmv_task            ; x16-kit/fm: the FM voices (its rts returns)

; events: start or let go of the notes in the mailbox (mb_n bytes in mb,
; 4 a note: song.h), the song player's and song.c's, and empty it,
; through the kit's psgv_ev_note and fmv_ev_note (which see). The 4th
; byte, d, makes the note quieter than the voice's volume (2026-12-23,
; a step's own volume). Uses A and X; keeps Y.
events:
        phy
        jsr vera_save           ; (for psgv_ev_note)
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
2:      tax                     ; a PSG note
        lda mb+1,y
        sta psgv_ev_lo
        lda mb+2,y
        sta psgv_ev_hi
        lda mb+3,y
        sta psgv_ev_d
        jsr psgv_ev_note
        jmp enext
erel:   and #$7F                ; let go
        cmp #NVOICES
        bcc 3f
        cmp #KIT_V
        bne erfm
        jmp ekrel
erfm:   sec                     ; an FM note: channel A - 16
        sbc #NVOICES
        tax
        jsr fmv_ev_off
        bra enext
3:      tax                     ; a PSG note (d $FF: cut, FADE's end)
        lda mb+3,y
        jsr psgv_ev_off
        bra enext
efm:    sec                     ; an FM note on channel A - 16
        sbc #NVOICES
        tax
        lda mb+1,y
        sta fmv_ev_kc
        lda mb+2,y
        sta fmv_ev_kf
        lda mb+3,y
        sta fmv_ev_d
        jsr fmv_ev_note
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
; note), the TL ones kept in fm_base for fmv_set, which writes them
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
        lda #$FF                ; for fmv_set to write the carriers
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
        jsr fmv_set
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
kcar:   .byte 8, 8, 8, 8, 12, 14, 14, 15   ; carriers by connection (x16-kit/fm fmv.c)

        .section .bank22.data.voiceirq,"aw",@progbits
e_ch:   .byte 0                 ; the kit's channel
k_g:    .byte 0                 ; the kit's: the drum
k_s:    .byte 0                 ; its slot
k_n:    .byte 0                 ; channels left to try
k_rr:   .byte 0                 ; the channel loaded last
k_frame: .byte 0                ; counts the frames with notes
k_rel:  .byte 0                 ; k_frame at the kit's last let go
k_v:    .byte 0
k_t:    .byte 0
kit_st: .fill KIT_CHANNELS, 1, 0   ; k_frame when each was hit
