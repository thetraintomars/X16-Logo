/* fmv_task.S — the FM voices' 60 Hz task (x16-kit/vsync, whose rules it
   keeps): each timed note counted down, and let go (key off, written to
   the YM2151 here) when it ends; and the fade (FMV_FADE) given to the
   sequencer notes sounding when it changes. In FMV_BANK if defined
   (fm_place.h), with the state (fmv.c): the program's vs_tasks maps
   that bank and calls fmv_task. Part of x16-kit (MIT licence; see
   README.md). From X16 Logo's x16/voiceirq.s.

   Also fmv_ev_note, fmv_ev_off and fmv_set, for a sequencer's own task
   (Logo's songs) to start and let go of notes from the interrupt, which
   cannot call the ROM: those write the chip themselves, through fv_put.
   A note's volume there is its carriers' TL registers, each the
   instrument's own level (fm_base) plus the attenuation, as the ROM's
   own attenuation adds.

   Each uses A and X and keeps Y. */
#include "fm_place.h"
#define FMV_SECT_(b) .bank##b.text.fmv_task
#define FMV_SECT(b) FMV_SECT_(b)
#define FMV_DSECT_(b) .bank##b.data.fmv_task
#define FMV_DSECT(b) FMV_DSECT_(b)
#if defined(FMV_BANK)
#define FMV_TASK_SECTION FMV_SECT(FMV_BANK)
#define FMV_DATA_SECTION FMV_DSECT(FMV_BANK)
#else
#define FMV_TASK_SECTION .text.fmv_task
#define FMV_DATA_SECTION .data.fmv_task
#endif

NFM         = 8                 ; fm.h FM_VOICES
YM_REG      = $9F40
YM_DATA     = $9F41             ; status when read: bit 7 busy

        .section FMV_TASK_SECTION,"ax",@progbits
        .globl fmv_task, fmv_ev_note, fmv_ev_off, fmv_set, fv_put
fmv_task:
        lda FMV_FADE            ; the fade changed: the sequencer notes
        cmp f_last              ; sounding get it
        beq 3f
        sta f_last
        ldx #NFM-1
1:      bit fm_song,x
        bpl 2f
        lda fv_state,x
        beq 2f
        lda fm_na,x
        jsr fmv_set
2:      dex
        bpl 1b
3:      ldx #NFM-1              ; the timed notes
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

/* fmv_ev_note: channel X, a note held until let go: key code fmv_ev_kc,
   fraction fmv_ev_kf; attenuation the voice (fm_att) plus fmv_ev_d
   (silent stays silent; at most 63 + 62), and the fade. */
fmv_ev_note:
        stx e_ch
        lda #2                  ; held
        sta fv_state,x
        lda fm_att,x
        cmp #$7F
        beq 4f
        clc
        adc fmv_ev_d
4:      sta fm_na,x
        lda #$80                ; a sequencer note
        sta fm_song,x
        lda fm_na,x
        jsr fmv_set
        lda e_ch                ; key code
        clc
        adc #$28
        tax
        lda fmv_ev_kc
        jsr fv_put
        lda e_ch                ; key fraction
        clc
        adc #$30
        tax
        lda fmv_ev_kf
        and #$FC
        jsr fv_put
        lda e_ch                ; off, then on with all four operators
        ldx #$08
        jsr fv_put
        lda e_ch
        ora #$78
        ldx #$08
        jsr fv_put
        ldx e_ch
        rts

/* fmv_ev_off: let go of channel X */
fmv_ev_off:
        stz fv_state,x
        phx
        txa
        ldx #$08
        jsr fv_put
        plx
        rts

/* fmv_set: channel X, note attenuation A (0 loud .. $7F silent): with
   the fade if it is a sequencer note, into its carriers TL registers
   (each the instrument level + it, at most $7F), if not there already.
   Keeps X and Y. */
fmv_set:
        cmp #$7F
        beq 1f
        bit fm_song,x
        bpl 1f
        clc
        adc FMV_FADE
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
        txa                     ; fm_base 4 bytes, ch * 4 ...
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

/* void fv_put(uint8_t data (A), uint8_t reg (X)): a YM2151 register,
   once the chip is not busy (from C with interrupts off, too) */
fv_put:
1:      bit YM_DATA
        bmi 1b
        stx YM_REG
        nop                     ; a moment between the two
        nop
        nop
        sta YM_DATA
        rts

        .section FMV_DATA_SECTION,"aw",@progbits
        .globl fmv_ev_kc, fmv_ev_kf, fmv_ev_d
fmv_ev_kc:      .byte 0
fmv_ev_kf:      .byte 0
fmv_ev_d:       .byte 0
e_ch:   .byte 0
e_d:    .byte 0                 ; the attenuation being written
e_car:  .byte 0                 ; carriers left to write
f_last: .byte 0                 ; FMV_FADE as fmv_task last saw it
