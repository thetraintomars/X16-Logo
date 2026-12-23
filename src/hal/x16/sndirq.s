; sndirq.s — the background sound queue (BGTONE): a task of the 60 Hz
; dispatcher (vsync.s), playing queued notes on PSG voice SND_BG_VOICE
; (14, Logo's voice 15; it was voice 1 until 2026-12-23).
;
; Why in the interrupt: BGTONE returns at once, so something outside the
; Logo program has to start each queued note when the previous one ends.
; vsync.s calls snd_task once a frame (on VSYNC), from code bank 11, with
; interrupts disabled; the rules for tasks are in vsync.s's header.
;
; The queue (written by sndbank.c snd_bg_add) is a ring of 16 notes in
; separate byte arrays in golden RAM: PSG frequency word (lo/hi), PSG
; register 2 (speakers + volume; 0 for a rest) and length in ticks
; (lo/hi, >= 1). C adds at bgq_tail, the task takes from bgq_head; each
; side writes only its own index, and C fills an entry before moving
; bgq_tail past it, so no locking is needed. bg_ticks counts down the
; note playing; bg_busy is 1 from a note's start until the queue runs
; dry.
;
; Uses A and X (as tasks may); VERA through vera_save / vera_restore.

VERA_ADDR_L = $9F20
VERA_ADDR_M = $9F21
VERA_ADDR_H = $9F22
VERA_DATA0  = $9F23
PSG_BGVOICE  = $1F9F8            ; SND_BG_VOICE's (14: Logo's 15) registers
QMASK       = 15                ; 16 entries

; golden RAM (src/core/memmap.h: GOLDEN_SOUND)
        .globl bgq_lo, bgq_hi, bgq_vol, bgq_tl, bgq_th
        .globl bgq_head, bgq_tail, bg_ticks, bg_busy
bgq_lo    = $0400               ; [16] PSG frequency word, low byte
bgq_hi    = $0410               ; [16]   high byte
bgq_vol   = $0420               ; [16] PSG register 2 ($C0|volume, 0 = rest)
bgq_tl    = $0430               ; [16] length in ticks, low byte
bgq_th    = $0440               ; [16]   high byte
bgq_head  = $0450               ; next entry to play (the task's)
bgq_tail  = $0451               ; next free entry (C's)
bg_ticks  = $0452               ; [2] ticks left of the note playing
bg_busy   = $0454               ; 1 while a queued note is playing

        .section .bank11.text.sndirq,"ax",@progbits

; snd_task_reset: an empty queue, nothing playing (vs_install, with
; interrupts off). Uses nothing but memory.
        .globl snd_task_reset
snd_task_reset:
        stz bgq_head
        stz bgq_tail
        stz bg_ticks
        stz bg_ticks+1
        stz bg_busy
        stz fmq_head            ; and BGPLAY's queue
        stz fmq_tail
        stz fm_ticks
        stz fm_ticks+1
        stz fm_busy
        rts

; snd_task: one frame. Count down the note playing; when it ends, start
; the next queued note, or silence the voice if the queue is empty.
        .globl snd_task
snd_task:
        lda bg_ticks
        ora bg_ticks+1
        beq next                ; nothing playing: try the queue
        lda bg_ticks            ; bg_ticks -= 1 (16-bit)
        bne 1f
        dec bg_ticks+1
1:      dec bg_ticks
        lda bg_ticks
        ora bg_ticks+1
        bne done                ; the note goes on
next:   ldx bgq_head
        cpx bgq_tail
        beq idle                ; queue empty
        jsr vera_save
        lda #<PSG_BGVOICE        ; port 0 at the voice's registers,
        sta VERA_ADDR_L         ; incrementing
        lda #>PSG_BGVOICE
        sta VERA_ADDR_M
        lda #$11                ; bit 16 of the address, increment 1
        sta VERA_ADDR_H
        lda bgq_lo,x            ; frequency word
        sta VERA_DATA0
        lda bgq_hi,x
        sta VERA_DATA0
        lda bgq_vol,x           ; speakers + volume (0: a rest)
        sta VERA_DATA0
        lda #$3F                ; square wave, 50% pulse
        sta VERA_DATA0
        jsr vera_restore
        lda bgq_tl,x            ; play for this many ticks
        sta bg_ticks
        lda bgq_th,x
        sta bg_ticks+1
        lda #1
        sta bg_busy
        inx                     ; entry used: hand it back to C
        txa
        and #QMASK
        sta bgq_head
done:   rts
idle:   lda bg_busy
        beq done                ; already silent
        jsr vera_save
        lda #<(PSG_BGVOICE+2)    ; register 2: volume 0, speakers off
        sta VERA_ADDR_L
        lda #>(PSG_BGVOICE+2)
        sta VERA_ADDR_M
        lda #$01                ; bit 16, no increment
        sta VERA_ADDR_H
        stz VERA_DATA0
        jsr vera_restore
        stz bg_busy
        rts

; ---- BGPLAY: FM channel 1 ----------------------------------------------
; The same pattern as snd_task, for the queue of YM2151 key codes in
; sndbank.c (fmq_kc/tl/th, a ring of 128 in this bank). A note is let go
; on its last tick, so the next one, even the same pitch, starts afresh.
; Writes go straight to the chip: the ROM's own ym_write turns
; interrupts off around each write, so this can't land between its
; register and data bytes.

YM_REG      = $9F40
YM_DATA     = $9F41             ; status when read: bit 7 busy
FM_CH       = 6                 ; hal.h FM_BG_CHANNEL
FMQMASK     = 127               ; hal.h FM_BG_QUEUE - 1
        .globl fm_task, fm_keyoff

fm_task:
        lda fm_ticks
        ora fm_ticks+1
        beq fnext               ; nothing playing: try the queue
        lda fm_ticks            ; fm_ticks -= 1 (16-bit)
        bne 1f
        dec fm_ticks+1
1:      dec fm_ticks
        lda fm_ticks+1
        bne fdone               ; plenty left
        lda fm_ticks
        beq fnext               ; ended: the next one
        cmp #1
        bne fdone
        jmp fm_keyoff           ; its last tick: let go
fnext:  ldx fmq_head
        cpx fmq_tail
        beq fidle               ; queue empty
        lda fmq_tl,x            ; how long
        sta fm_ticks
        lda fmq_th,x
        sta fm_ticks+1
        lda fmq_kc,x            ; which note, kept while the entry
        pha                     ; is handed back to C
        inx
        txa
        and #FMQMASK
        sta fmq_head
        lda #1
        sta fm_busy
        jsr fm_keyoff           ; the last note off
        pla
        cmp #$FF                ; a rest: stay quiet
        beq fdone
        ldx #$28+FM_CH          ; key code
        jsr ym_put
        lda #0
        ldx #$30+FM_CH          ; no fraction
        jsr ym_put
        lda #$78+FM_CH          ; key on, all four operators
        ldx #$08
        jmp ym_put
fdone:  rts
fidle:  lda fm_busy
        beq fdone               ; already quiet
        stz fm_busy
        ; fall through: let go

; fm_keyoff: let go of channel 1's note (also from C, interrupts off).
; Uses A and X.
fm_keyoff:
        lda #FM_CH
        ldx #$08
        ; fall through

; ym_put: write A to YM2151 register X, once the chip isn't busy.
ym_put:
1:      bit YM_DATA
        bmi 1b
        stx YM_REG
        nop                     ; give the chip a moment between the two
        nop
        nop
        sta YM_DATA
        rts
