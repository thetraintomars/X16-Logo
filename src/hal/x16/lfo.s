; lfo.s — the ROM calls for the YM2151's LFO (code bank 21, from lfo.c):
; a register written, and read back from the ROM's copy. As voicefm.s
; (bank 22), whose rules these follow: the audio routines are in ROM
; bank 10, mapped in through the ROM bank register and put back; the
; ROM uses r0-r15, so llvm-mos's callee-saved rc20-rc29 ($0E-$17) are
; kept in golden RAM meanwhile (the save area fm.s and voicefm.s use:
; none of them nests, and none is called from the interrupt).

ROM_BANK    = $01
AUDIO_BANK  = $0A
ZP_SAVED    = $0E               ; rc20-rc29
ZP_COUNT    = 10
SAVE_AREA   = $0460             ; [10] (memmap.h GOLDEN_SOUND)
SAVE_ROM    = $046A

ym_read     = $C081             ; .X = register -> .A, from the ROM's copy
ym_write    = $C08A             ; .X = register, .A = value (and the copy)

        .section .bank21.text.lfo,"ax",@progbits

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

; void lfo_rom_write(uint8_t val /*A*/, uint8_t reg /*X*/)
        .globl lfo_rom_write
lfo_rom_write:
        jsr enter
        jsr ym_write
        jmp leave

; uint8_t lfo_rom_read(uint8_t reg /*A*/): as the ROM last wrote it, with
; no attenuation added
        .globl lfo_rom_read
lfo_rom_read:
        tax
        jsr enter
        clc                     ; as written
        jsr ym_read
        jmp leave
