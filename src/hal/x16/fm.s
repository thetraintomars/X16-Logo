; fm.s — the YM2151 (FM) through the ROM's audio bank: play a note
; string, load a patch, release a channel. Code bank 11 (BANK_SOUND),
; called from sndbank.c.
;
; Why the ROM: its FMPLAY string player (bas_fmplaystring, the one X16
; BASIC uses) and its 162 instrument patches cost us nothing.
;
; The audio routines are in ROM bank 10 ($0A) at $C000-; we map it in
; through the ROM bank register ($01) and put the old bank back, as the
; Programmer's Reference Guide (ch. 11) allows. Our code runs from RAM
; ($A000-$BFFF), which the ROM bank doesn't affect.
;
; The ROM uses the KERNAL's r0-r15 ($02-$21) freely. llvm-mos keeps its
; callee-saved registers rc20-rc29 at $0E-$17, inside them, so those
; are copied to golden RAM before each call and back after (the
; caller-saved ones may be lost across any call anyway).
;
; The note string must be in low RAM: FM_TEXT, in golden RAM too
; (src/core/memmap.h).

ROM_BANK    = $01
AUDIO_BANK  = $0A
ZP_SAVED    = $0E               ; rc20-rc29
ZP_COUNT    = 10
SAVE_AREA   = $0460             ; [10] (memmap.h GOLDEN_SOUND)
SAVE_ROM    = $046A             ; the ROM bank before the call
FM_TEXT     = $0500             ; the note string (memmap.h FM_TEXT)

bas_fmplaystring    = $C006     ; .A = length, .X/.Y = string
bas_playstringvoice = $C00C     ; .A = channel; keeps .A .X
ym_loadpatch        = $C069     ; .A = channel, C set: .X = patch number
ym_release          = $C084     ; .A = channel
ym_write            = $C08A     ; .X = register, .A = value

        .globl fm_chosen
fm_chosen   = $04F0             ; hal.h: INSTRUMENT has chosen (memmap.h)

        .section .bank11.text.fm,"ax",@progbits

; Save rc20-rc29 and the ROM bank, and map the audio bank in. Keeps A, X.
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

; Undo enter. Keeps A.
leave:
        ldy SAVE_ROM
        sty ROM_BANK
        ldy #ZP_COUNT-1
1:      ldx SAVE_AREA,y
        stx ZP_SAVED,y
        dey
        bpl 1b
        rts

; void fm_play_text(uint8_t channel /*A*/, uint8_t len /*X*/): play the
; len characters at FM_TEXT on FM channel `channel`; returns when the
; string has played, or when the STOP key is pressed
        .globl fm_play_text
fm_play_text:
        jsr enter
        jsr bas_playstringvoice ; the channel for the player; keeps A, X
        txa                     ; A = length
        ldx #<FM_TEXT
        ldy #>FM_TEXT
        jsr bas_fmplaystring
        jmp leave

; void fm_patch(uint8_t channel /*A*/, uint8_t patch /*X*/): load ROM
; instrument `patch` into the channel
        .globl fm_patch
fm_patch:
        jsr enter
        pha
        sec                     ; X is a patch number, not an address
        jsr ym_loadpatch
        pla                     ; no wobble of its own (2026-12-23): only
        clc                     ; SETVIBRATO and SETTREMOLO's (the LFO
        adc #$38                ; is off until SETWOBBLE and its kin)
        tax
        lda #0
        jsr ym_write
        jmp leave

; void fm_release(uint8_t channel /*A*/): release the note playing
        .globl fm_release
fm_release:
        jsr enter
        jsr ym_release
        jmp leave
