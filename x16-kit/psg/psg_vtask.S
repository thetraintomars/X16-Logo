/* psg_vtask.S — the PSG voices' 60 Hz task (x16-kit/vsync, whose rules
   it keeps): steps every voice's envelope and note length once a frame,
   and writes a voice's volume register when it changes. In PSGV_BANK
   if defined (psg_place.h), with the state (psg_voices.c's v_* arrays):
   the program's vs_tasks maps that bank and calls psgv_task. Part of
   x16-kit (MIT licence; see README.md). From X16 Logo's x16/voiceirq.s.

   Also psgv_ev_note and psgv_ev_off, for a sequencer's own task (Logo's
   songs) to start and let go of notes from the interrupt.

   psgv_task uses A and X and keeps Y (Y says, inside, whether VERA has
   been saved yet: it is saved only if a volume register has to be
   written). */
#include "psg_place.h"
#define PSGV_SECT_(b) .bank##b.text.psgv
#define PSGV_SECT(b) PSGV_SECT_(b)
#define PSGV_DSECT_(b) .bank##b.data.psgv
#define PSGV_DSECT(b) PSGV_DSECT_(b)
#if defined(PSGV_BANK)
#define PSGV_SECTION PSGV_SECT(PSGV_BANK)
#define PSGV_DATA_SECTION PSGV_DSECT(PSGV_BANK)
#else
#define PSGV_SECTION .text.psgv
#define PSGV_DATA_SECTION .data.psgv
#endif

VERA_ADDR_L = $9F20
VERA_ADDR_M = $9F21
VERA_ADDR_H = $9F22
VERA_DATA0  = $9F23
NVOICES     = 16                ; psg.h VOICES
V_REWRITE   = $01               ; psg.h: write the volume next frame

        .section PSGV_SECTION,"ax",@progbits
        .globl psgv_task, psgv_ev_note, psgv_ev_off
psgv_task:
        lda v_on
        bne 1f
        rts                     ; no note yet: nothing to do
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
        bit v_song,x            ; (a sequencer note: less the fade)
        bpl 2f
        sec
        sbc PSGV_FADE
        bcs 2f
        lda #0
2:      ora v_pan,x
vwrite: cmp v_last,x            ; A: the volume register new value
        beq vnext
        sta v_last,x
        cpy #0
        bne 1f
        jsr vera_save           ; once, for the first write (uses A)
        ldy #1
1:      txa                     ; voice x register 2: $1F9C2 + 4x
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
        rts

/* psgv_ev_note: voice X, a note held until let go: frequency word
   psgv_ev_lo/hi, the voice envelope (t_*, voice_shape) as voice_start
   takes it, but psgv_ev_d lower: the peak and sustain d less (the
   volume register counts in steps of loudness, so lower is quieter by
   the same at any level). VERA saved by the caller. Uses A, keeps X, Y. */
psgv_ev_note:
        lda t_peak,x            ; peak - d, not below 0
        sec
        sbc psgv_ev_d
        bcs 1f
        lda #0
1:      sta v_peak,x
        lda t_sus,x             ; sustain - d
        sec
        sbc psgv_ev_d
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
        lda #V_REWRITE          ; the volume: written by the task steps
        sta v_last,x
        lda #$80                ; a sequencer note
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
        lda psgv_ev_lo          ; frequency
        sta VERA_DATA0
        lda psgv_ev_hi
        sta VERA_DATA0
        lda #0                  ; silent until its first step
        sta VERA_DATA0
        lda v_wave,x
        sta VERA_DATA0
        rts

/* psgv_ev_off: let go of voice X: its release starts, or with A = $FF
   it is cut, silent at once (Logo: FADE end). Uses A, keeps X, Y. */
psgv_ev_off:
        cmp #$FF
        bne 4f
        stz v_phase,x
        stz v_lvl_hi,x
        stz v_lvl_lo,x
        rts
4:      lda v_phase,x           ; sounding, not releasing yet?
        beq 3f
        cmp #4
        bcs 3f
        lda #4
        sta v_phase,x
        stz v_tk_lo,x
        stz v_tk_hi,x
3:      rts

        .section PSGV_DATA_SECTION,"aw",@progbits
        .globl psgv_ev_lo, psgv_ev_hi, psgv_ev_d
psgv_ev_lo:     .byte 0
psgv_ev_hi:     .byte 0
psgv_ev_d:      .byte 0
