/* song_events.S — the mailbox's notes played (song.h mb): each started
   or let go on its voice through x16-kit/psg's psgv_ev_note and
   x16-kit/fm's fmv_ev_note, and the drum kit's notes on SETDRUM's voice
   (song_drum_map) or as the ROM's FM drums, loaded onto kit_pool's FM
   channels here (the interrupt can't call the ROM: from copies,
   song_kit.c's kit_data). In SONG_KIT_BANK if defined (song_place.h),
   with the voices: the program's voice task maps it and calls
   song_events before psgv_task and fmv_task. Part of x16-kit (MIT
   licence; see README.md). From X16 Logos x16/voiceirq.s.

   Uses A and X; keeps Y. */
#include "song_place.h"
#define SONG_KSECT_(b) .bank##b.text.song_events
#define SONG_KSECT(b) SONG_KSECT_(b)
#define SONG_KDSECT_(b) .bank##b.data.song_events
#define SONG_KDSECT(b) SONG_KDSECT_(b)
#if defined(SONG_KIT_BANK)
#define SONG_KIT_SECTION SONG_KSECT(SONG_KIT_BANK)
#define SONG_KIT_DATA_SECTION SONG_KDSECT(SONG_KIT_BANK)
#else
#define SONG_KIT_SECTION .text.song_events
#define SONG_KIT_DATA_SECTION .data.song_events
#endif

NVOICES     = 16                ; psg.h VOICES
MB_SIZE     = 64                ; song.h SONG_MB * 4
KIT_V       = 24                ; song.h SONG_KIT_V
KIT_SLOTS   = 10                ; song.h SONG_KIT_SLOTS
KIT_MAPS    = 12
KIT_CHANNELS = 6
KIT_REC     = 28                ; a slots bytes (song_kit.c kit_data)

        .section SONG_KIT_SECTION,"ax",@progbits
        .globl song_events
song_events:
        lda mb_n                ; any notes this frame?
        bne events
        rts

; events: start or let go of the notes in the mailbox (mb_n bytes in mb,
; 4 a note: song.h), the song players and song.cs, and empty it,
; through the kits psgv_ev_note and fmv_ev_note (which see). The 4th
; byte, d, makes the note quieter than the voices volume (2026-12-23,
; a steps own volume). Uses A and X; keeps Y.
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
3:      tax                     ; a PSG note (d $FF: cut, FADEs end)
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
; a voice becomes that voices note, and is done again (edisp). Else it
; is the ROMs FM drum (copied into a slot, kit_sg/kit_data): on the kit
; channel that has it loaded, else loaded first onto the next one that
; this frame hasnt hit (from k_rr, round). Uses A and X; keeps Y.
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
ekmap:  lda kit_mv,x            ; SETDRUMs: that voices note
        sta mb,y
        lda kit_mlo,x
        sta mb+1,y
        lda kit_mhi,x
        sta mb+2,y
        lda mb,y
        jmp edisp

; the slots drum onto channel X: its registers from kit_data (in
; song_kit.c order: $20, $38, then $40-$F8 by 8; then KC and KF, at the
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

; the drum on kit channel X: ds attenuation (and the fades), then its
; key code and fraction, off and on
ekplay: stx e_ch
        lda k_frame
        sta kit_st,x
        lda #2                  ; held
        sta fv_state,x
        lda mb+3,y
        sta fm_na,x
        lda #$80                ; the songs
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
; channels sounding, and SETDRUMs voices, through more notes in the
; mailbox (with this ones d: $FF cuts). Uses A and X; keeps Y.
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

; kptr: kgets address at slot k_ss data, kit_data + 28 k_s. Keeps Y;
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

; kget: the slots byte Y (address written by kptr: this code is in RAM)
kget:
kld:    lda $FFFF,y
        rts

kbits:  .byte 1, 2, 4, 8, 16, 32
kcar:   .byte 8, 8, 8, 8, 12, 14, 14, 15   ; carriers by connection (x16-kit/fm fmv.c)

        .section SONG_KIT_DATA_SECTION,"aw",@progbits
e_ch:   .byte 0                 ; the kits channel
k_g:    .byte 0                 ; the kits: the drum
k_s:    .byte 0                 ; its slot
k_n:    .byte 0                 ; channels left to try
k_rr:   .byte 0                 ; the channel loaded last
k_frame: .byte 0                ; counts the frames with notes
k_rel:  .byte 0                 ; k_frame at the kits last let go
k_v:    .byte 0
k_t:    .byte 0
kit_st: .fill KIT_CHANNELS, 1, 0   ; k_frame when each was hit
