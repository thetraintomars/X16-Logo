/* fm_rom.S — the YM2151 through the ROM's audio bank: play a note
   string, load an instrument, let a channel's note go. FM_BANK if
   defined (fm_place.h). Part of x16-kit (MIT licence; see README.md).
   From X16 Logo's x16/fm.s.

   Why the ROM: its FMPLAY string player (bas_fmplaystring, the one X16
   BASIC uses) and its 162 instruments cost a program nothing.

   The audio routines are in ROM bank 10 at $C000-; they are mapped in
   through the ROM bank register ($01) and the old bank put back, as the
   Programmer's Reference Guide (ch. 11) allows. This code runs from RAM
   ($A000-$BFFF or low RAM), which the ROM bank does not affect.

   The ROM uses the KERNAL's r0-r15 ($02-$21) freely. llvm-mos keeps its
   callee-saved registers rc20-rc29 at $0E-$17, inside them, so those
   are copied to FM_ZP_SAVE before each call and back after (the
   caller-saved ones may be lost across any call anyway).

   The note string must be in low RAM (fm.c's fm_text). */
#include "fm_place.h"
#define FM_SECT_(b) .bank##b.text.fm_rom
#define FM_SECT(b) FM_SECT_(b)
#if defined(FM_BANK)
#define FM_ROM_SECTION FM_SECT(FM_BANK)
#else
#define FM_ROM_SECTION .text.fm_rom
#endif

ROM_BANK    = $01
AUDIO_BANK  = $0A
ZP_SAVED    = $0E               ; rc20-rc29
ZP_COUNT    = 10
#if defined(FM_ZP_SAVE)
SAVE_AREA   = FM_ZP_SAVE        ; [10]
SAVE_ROM    = FM_ZP_SAVE + 10   ; the ROM bank before the call
#else
        .section .bss.fm_rom,"aw",@nobits
        .globl fm_zp_save       ; fmv_rom.S uses it too
fm_zp_save:
SAVE_AREA:  .zero 10
SAVE_ROM:   .zero 1
#endif
#if defined(FM_TEXT)
fm_text_buf = FM_TEXT
#else
        .globl fm_text_buf      ; the buffer in fm.c, when it has one
#endif

bas_fmplaystring    = $C006     ; .A = length, .X/.Y = string
bas_playstringvoice = $C00C     ; .A = channel; keeps .A .X
ym_loadpatch        = $C069     ; .A = channel, C set: .X = patch number
ym_release          = $C084     ; .A = channel
ym_write            = $C08A     ; .X = register, .A = value

        .section FM_ROM_SECTION,"ax",@progbits

/* Save rc20-rc29 and the ROM bank, and map the audio bank in. Keeps A, X. */
enter:
        ldy #ZP_COUNT-1
1:      pha
        lda ZP_SAVED,y
        sta SAVE_AREA,y
        pla
        dey
        bpl 1b
        ldy ROM_BANK
        sty SAVE_ROM
        ldy #AUDIO_BANK
        sty ROM_BANK
        rts

/* Undo enter. Keeps A. */
leave:
        ldy SAVE_ROM
        sty ROM_BANK
        ldy #ZP_COUNT-1
1:      ldx SAVE_AREA,y
        stx ZP_SAVED,y
        dey
        bpl 1b
        rts

/* void fm_play_text(uint8_t channel (A), uint8_t len (X)): play the len
   characters at fm_text on the channel; returns when the string has
   played, or when the STOP key is pressed */
        .globl fm_play_text
fm_play_text:
        jsr enter
        jsr bas_playstringvoice ; the channel for the player; keeps A, X
        txa                     ; A = length
        ldx #<fm_text_buf
        ldy #>fm_text_buf
        jsr bas_fmplaystring
        jmp leave

/* void fm_patch(uint8_t channel (A), uint8_t patch (X)): load ROM
   instrument patch onto the channel */
        .globl fm_patch
fm_patch:
        jsr enter
        pha
        sec                     ; X is a patch number, not an address
        jsr ym_loadpatch
        pla                     ; no wobble of its own: only the program
        clc                     ; sets the LFO (its register $38 + channel)
        adc #$38
        tax
        lda #0
        jsr ym_write
        jmp leave

/* void fm_release(uint8_t channel (A)): let the note playing go */
        .globl fm_release
fm_release:
        jsr enter
        jsr ym_release
        jmp leave
