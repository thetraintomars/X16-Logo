; voicefm.s — the FM voices' calls into the ROM's audio bank (code bank
; 22, from voices.c): instrument, attenuation, panning, a note on, a
; note let go. As fm.s (bank 11), whose rules these follow: the audio
; routines are in ROM bank 10 at $C000-, mapped in through the ROM bank
; register and put back; the ROM uses r0-r15 ($02-$21), so llvm-mos's
; callee-saved rc20-rc29 ($0E-$17) are kept in golden RAM meanwhile.
; The save area is fm.s's: the two never nest (neither is called from
; the interrupt, which writes key offs to the chip itself, voiceirq.s).
;
; The ROM's YM2151 writes turn interrupts off around each register, so
; voiceirq.s's own writes never land between a register and its value.

ROM_BANK    = $01
AUDIO_BANK  = $0A
ZP_SAVED    = $0E               ; rc20-rc29
ZP_COUNT    = 10
SAVE_AREA   = $0460             ; [10] (memmap.h GOLDEN_SOUND)
SAVE_ROM    = $046A

notecon_midi2fm = $C03C         ; .X = MIDI note -> .X = key code
ym_loadpatch    = $C069         ; .A = channel, C set: .X = patch number;
                                ; C clear: .X/.Y = a patch's address
ym_playnote     = $C072         ; .A = channel, .X = KC, .Y = KF, C clear: trigger
ym_setatten     = $C075         ; .A = channel, .X = 0 (loud) .. $7F (silent)
ym_setpan       = $C07E         ; .A = channel, .X = 1 left, 2 right, 3 both
ym_release      = $C084         ; .A = channel
ym_read         = $C081         ; .X = register -> .A, from the ROM's copy
ym_setdrum      = $C078         ; .A = channel, .X = drum (25-87): patch, KC, KF
ym_write        = $C08A         ; .X = register, .A = value (and the ROM's copy)

        .section .bank22.text.voicefm,"ax",@progbits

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

; Undo enter.
leave:
        ldy SAVE_ROM
        sty ROM_BANK
        ldy #ZP_COUNT-1
1:      ldx SAVE_AREA,y
        stx ZP_SAVED,y
        dey
        bpl 1b
        rts

; void fv_rom_play(uint8_t ch /*A*/, uint8_t midi /*X*/): key code from
; the MIDI note, fraction fv_kf (the KF register: 64ths in bits 7-2),
; and the note on (released first, so it starts again)
        .globl fv_rom_play
fv_rom_play:
        jsr enter
        pha
        jsr notecon_midi2fm     ; X = key code
        ldy fv_kf
        pla
        clc                     ; trigger
        jsr ym_playnote
        jmp leave

; void fv_rom_patch(uint8_t ch /*A*/, uint8_t patch /*X*/)
        .globl fv_rom_patch
fv_rom_patch:
        jsr enter
        sec                     ; X is a patch number
        jsr ym_loadpatch
        jmp leave

; void fv_rom_own(uint8_t ch /*A*/): fmv_own's 26 bytes (voices.c, in
; this bank, which stays mapped: the ROM reads the patch from the RAM
; bank it was called with)
        .globl fv_rom_own
fv_rom_own:
        jsr enter
        ldx #<fmv_own
        ldy #>fmv_own
        clc                     ; X/Y is an address
        jsr ym_loadpatch
        jmp leave

; void fv_rom_atten(uint8_t ch /*A*/, uint8_t atten /*X*/)
        .globl fv_rom_atten
fv_rom_atten:
        jsr enter
        jsr ym_setatten
        jmp leave

; void fv_rom_pan(uint8_t ch /*A*/, uint8_t pan /*X*/)
        .globl fv_rom_pan
fv_rom_pan:
        jsr enter
        jsr ym_setpan
        jmp leave

; void fv_rom_release(uint8_t ch /*A*/)
        .globl fv_rom_release
fv_rom_release:
        jsr enter
        jsr ym_release
        jmp leave

; void fv_rom_drum(uint8_t ch /*A*/, uint8_t drum /*X*/): the ROM's drum
; onto the channel (its patch, key code and fraction; not played)
        .globl fv_rom_drum
fv_rom_drum:
        jsr enter
        jsr ym_setdrum
        jmp leave

; void fv_rom_write(uint8_t value /*A*/, uint8_t reg /*X*/): a register,
; through the ROM (which keeps its copy, and adds its attenuation to a
; carrier's TL)
        .globl fv_rom_write
fv_rom_write:
        jsr enter
        jsr ym_write
        jmp leave

; uint8_t fv_rom_read(uint8_t reg /*A*/): a YM2151 register as the ROM
; last wrote it (its copy in RAM bank 0; the chip can't be read), with
; no attenuation added: for fmv_levels and the test checksum
        .globl fv_rom_read
fv_rom_read:
        tax
        jsr enter
        clc                     ; as written
        jsr ym_read
        pha
        jsr leave
        pla
        rts
