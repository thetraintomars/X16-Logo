; sndirq.s — the background sound queue (BGTONE), played by the 60 Hz
; VSYNC interrupt on PSG voice 1.
;
; Why an interrupt: BGTONE returns at once, so something outside the
; Logo program has to start each queued note when the previous one ends.
; bg_irq is chained in front of the KERNAL's handler (vector CINV at
; $0314) and runs on every interrupt, but only counts on VSYNC (VERA ISR
; bit 0). It is installed by the first BGTONE (snd_bg_add in sound.c),
; after the code banks are loaded, and removed at exit.
;
; Where things live, to keep low RAM for the C stack:
;  - bg_irq, the resident part, only maps code bank 11 (BANK_SOUND in
;    src/core/bank.h) in, calls bg_tick there and puts the bank back;
;  - bg_tick, its helpers and snd_irq_install (called by sndbank.c)
;    are in code bank 11;
;  - the queue and the handler's variables are in "golden RAM" $0400-
;    $045A (free on the X16; listed in src/core/memmap.h).
;
; The same handler samples the mouse (MOUSEPOS, BUTTON, CLICKPOS), once
; mouse_start (sndbank.c) has turned ms_on on, so presses between the
; Logo program's looks aren't lost: see mouse_tick.
;
; The queue (written by sound.c) is a ring of 16 notes in separate byte
; arrays: PSG frequency word (lo/hi), PSG register 2 (speakers + volume;
; 0 for a rest) and length in ticks (lo/hi, >= 1). C adds at bgq_tail,
; the handler takes from bgq_head; each side writes only its own index,
; and C fills an entry before moving bgq_tail past it, so no locking is
; needed. bg_ticks counts down the note playing; bg_busy is 1 from a
; note's start until the queue runs dry.
;
; The handler may interrupt the main program in the middle of a VERA
; access, so it saves VERA's CTRL and data port 0's address, uses port
; 0, and puts both back. It uses only A and X, which the KERNAL saved
; before jumping through CINV (mouse_tick also uses Y, and saves it).

VERA_ADDR_L = $9F20
VERA_ADDR_M = $9F21
VERA_ADDR_H = $9F22
VERA_DATA0  = $9F23
VERA_CTRL   = $9F25
VERA_ISR    = $9F27
RAM_BANK    = $00
CINV        = $0314             ; KERNAL IRQ vector
PSG_VOICE1  = $1F9C4            ; voice 1's 4 registers in VRAM
QMASK       = 15                ; 16 entries
BANK_SOUND  = 11                ; must match src/core/bank.h

; golden RAM (src/core/memmap.h: GOLDEN_SOUND)
        .globl bgq_lo, bgq_hi, bgq_vol, bgq_tl, bgq_th
        .globl bgq_head, bgq_tail, bg_ticks, bg_busy
bgq_lo    = $0400               ; [16] PSG frequency word, low byte
bgq_hi    = $0410               ; [16]   high byte
bgq_vol   = $0420               ; [16] PSG register 2 ($C0|volume, 0 = rest)
bgq_tl    = $0430               ; [16] length in ticks, low byte
bgq_th    = $0440               ; [16]   high byte
bgq_head  = $0450               ; next entry to play (handler's)
bgq_tail  = $0451               ; next free entry (C's)
bg_ticks  = $0452               ; [2] ticks left of the note playing
bg_busy   = $0454               ; 1 while a queued note is playing
old_vec   = $0455               ; [2] the KERNAL's handler
save_ctrl = $0457               ; VERA state while the handler runs
save_l    = $0458
save_m    = $0459
save_h    = $045A

; the mouse (golden RAM; src/core/memmap.h, sound.h)
        .globl ms_on, ms_x, ms_y, ms_b, ms_click, ms_cx, ms_cy
ms_on     = $0470               ; 1: sample the mouse each VSYNC
ms_x      = $0471               ; [2] position in pixels
ms_y      = $0473               ; [2]
ms_b      = $0475               ; buttons held
ms_prev   = $0476               ; buttons held at the last VSYNC
ms_click  = $0477               ; last press: 1 left, 2 right, 3 middle
ms_cx     = $0478               ; [2] where it was
ms_cy     = $047A               ; [2]
MOUSE_GET = $FF6B               ; KERNAL: X = zero-page address for x, y
R0        = $02                 ; KERNAL r0-r1, where MOUSE_GET puts them

; ---- resident -------------------------------------------------------

        .section .text.sndirq,"ax",@progbits

; void snd_irq_remove(void): put the KERNAL's handler back
        .globl snd_irq_remove
snd_irq_remove:
        sei
        lda old_vec
        sta CINV
        lda old_vec+1
        sta CINV+1
        cli
        rts

; the interrupt entry: run bg_tick from code bank 11, whatever bank the
; interrupted program had mapped in, then go on to the KERNAL handler
bg_irq:
        lda RAM_BANK
        pha
        lda #BANK_SOUND
        sta RAM_BANK
        jsr bg_tick
        pla
        sta RAM_BANK
        jmp (old_vec)

; ---- code bank 11 ---------------------------------------------------

        .section .bank11.text.sndirq,"ax",@progbits

; void snd_irq_install(void): empty queue, then chain bg_irq in front of
; the KERNAL handler
        .globl snd_irq_install
snd_irq_install:
        sei                     ; no interrupt while the vector is half-set
        stz bgq_head
        stz bgq_tail
        stz bg_ticks
        stz bg_ticks+1
        stz bg_busy
        stz ms_prev
        stz ms_click
        lda CINV
        sta old_vec
        lda CINV+1
        sta old_vec+1
        lda #<bg_irq
        sta CINV
        lda #>bg_irq
        sta CINV+1
        cli
        rts


; Save VERA's CTRL and port 0's address, and select port 0.
vera_save:
        lda VERA_CTRL
        sta save_ctrl
        and #$7E                ; ADDRSEL = 0; never set bit 7 (reset)
        sta VERA_CTRL
        lda VERA_ADDR_L
        sta save_l
        lda VERA_ADDR_M
        sta save_m
        lda VERA_ADDR_H
        sta save_h
        rts

; Put back what vera_save saved.
vera_restore:
        lda save_l              ; ADDRSEL is still 0: port 0's address
        sta VERA_ADDR_L
        lda save_m
        sta VERA_ADDR_M
        lda save_h
        sta VERA_ADDR_H
        lda save_ctrl
        and #$7F
        sta VERA_CTRL           ; the caller's ADDRSEL/DCSEL back
        rts

; Sample the mouse: position and buttons into ms_x/ms_y/ms_b, and a
; new press (a button down now that wasn't last time) into ms_click with
; its position. MOUSE_GET writes x and y to zero page r0-r1 ($02-$05),
; which the interrupted program may be using, so they are saved on the
; stack and put back. (The KERNAL's own interrupt code does the same
; around its MOUSE_GET. It sets the interrupt flag and maps RAM bank 0
; while it runs, then puts our bank back.) Uses A and X; saves Y.
mouse_tick:
        phy
        ldy #3
1:      lda R0,y                ; save r0-r1
        pha
        dey
        bpl 1b
        ldx #R0
        jsr MOUSE_GET           ; A = buttons (X = wheel, unused)
        and #7                  ; left, right, middle
        sta ms_b
        lda R0                  ; position
        sta ms_x
        lda R0+1
        sta ms_x+1
        lda R0+2
        sta ms_y
        lda R0+3
        sta ms_y+1
        ldy #0
2:      pla                     ; r0-r1 back
        sta R0,y
        iny
        cpy #4
        bne 2b
        lda ms_prev             ; pressed since last time?
        eor #$FF
        and ms_b
        beq 5f
        ldx #1                  ; which: left (bit 0) first, then right,
3:      lsr                     ; then middle
        bcs 4f
        inx
        bra 3b
4:      stx ms_click
        lda ms_x                ; and where
        sta ms_cx
        lda ms_x+1
        sta ms_cx+1
        lda ms_y
        sta ms_cy
        lda ms_y+1
        sta ms_cy+1
5:      lda ms_b
        sta ms_prev
        ply
        rts

; One interrupt: on VSYNC, sample the mouse if it's on, count down the
; note playing; when it ends, start the next queued note, or silence
; voice 1 if the queue is empty.
bg_tick:
        lda VERA_ISR
        and #1                  ; VSYNC?
        beq done                ; another interrupt: nothing to count
        lda ms_on
        beq 1f
        jsr mouse_tick
1:      lda bg_ticks
        ora bg_ticks+1
        beq next                ; nothing playing: try the queue
        lda bg_ticks            ; bg_ticks -= 1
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
        lda #<PSG_VOICE1
        sta VERA_ADDR_L
        lda #>PSG_VOICE1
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
        lda #<(PSG_VOICE1+2)    ; register 2: volume 0, speakers off
        sta VERA_ADDR_L
        lda #>(PSG_VOICE1+2)
        sta VERA_ADDR_M
        lda #$01                ; bit 16, no increment
        sta VERA_ADDR_H
        stz VERA_DATA0
        jsr vera_restore
        stz bg_busy
        rts
