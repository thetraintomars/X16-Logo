/* psg_task.S — the background queue, a 60 Hz task (x16-kit/vsync, whose
   rules it keeps): plays the queued notes on PSG voice SND_BG_VOICE.
   Part of x16-kit (MIT licence; see README.md). From X16 Logo's
   x16/sndirq.s. Settings: psg_place.h (PSG_TASK_SECTION, PSG_QUEUE,
   SND_BG_VOICE).

   Why in the interrupt: snd_bg_add returns at once, so something outside
   the program has to start each queued note when the one before ends.
   The program calls snd_task once a frame from its vs_tasks.

   The queue (written by psg.c snd_bg_add) is a ring of 16 notes in five
   byte arrays: PSG frequency word (lo, hi), PSG register 2 (speakers and
   volume; 0 for a rest) and length in ticks (lo, hi; at least 1). C adds
   at bgq_tail, the task takes from bgq_head; each side writes only its
   own index, and C fills an entry before moving bgq_tail past it, so no
   locking is needed. bg_ticks counts down the note playing; bg_busy is
   1 from a note start until the queue runs dry.

   Uses A and X (as tasks may); VERA through vera_save / vera_restore. */
#include "psg_place.h"
#if !defined(PSG_TASK_SECTION)
#define PSG_TASK_SECTION .text.psg_task
#endif

VERA_ADDR_L = $9F20
VERA_ADDR_M = $9F21
VERA_ADDR_H = $9F22
VERA_DATA0  = $9F23
PSG_BGVOICE = $1F9C0 + 4 * SND_BG_VOICE ; the voice registers
QMASK       = 15                        ; 16 entries

        .globl bgq_lo, bgq_hi, bgq_vol, bgq_tl, bgq_th
        .globl bgq_head, bgq_tail, bg_ticks, bg_busy
#if defined(PSG_QUEUE)
bgq_lo    = PSG_QUEUE                   ; [16] frequency word, low byte
bgq_hi    = PSG_QUEUE + 16              ; [16]   high byte
bgq_vol   = PSG_QUEUE + 32              ; [16] register 2 ($C0|volume, 0 = rest)
bgq_tl    = PSG_QUEUE + 48              ; [16] length in ticks, low byte
bgq_th    = PSG_QUEUE + 64              ; [16]   high byte
bgq_head  = PSG_QUEUE + 80              ; next entry to play (the task)
bgq_tail  = PSG_QUEUE + 81              ; next free entry (C)
bg_ticks  = PSG_QUEUE + 82              ; [2] ticks left of the note playing
bg_busy   = PSG_QUEUE + 84              ; 1 while a queued note is playing
#else
        .section .bss.psg_queue,"aw",@nobits
bgq_lo:   .zero 16
bgq_hi:   .zero 16
bgq_vol:  .zero 16
bgq_tl:   .zero 16
bgq_th:   .zero 16
bgq_head: .zero 1
bgq_tail: .zero 1
bg_ticks: .zero 2
bg_busy:  .zero 1
#endif

        .section PSG_TASK_SECTION,"ax",@progbits

/* snd_task_reset: an empty queue, nothing playing (vs_tasks_reset, with
   interrupts off). Uses nothing but memory. */
        .globl snd_task_reset
snd_task_reset:
        stz bgq_head
        stz bgq_tail
        stz bg_ticks
        stz bg_ticks+1
        stz bg_busy
        rts

/* snd_task: one frame. Count down the note playing; when it ends, start
   the next queued note, or silence the voice if the queue is empty. */
        .globl snd_task
snd_task:
        lda bg_ticks
        ora bg_ticks+1
        beq next                        ; nothing playing: try the queue
        lda bg_ticks                    ; bg_ticks -= 1 (16-bit)
        bne 1f
        dec bg_ticks+1
1:      dec bg_ticks
        lda bg_ticks
        ora bg_ticks+1
        bne done                        ; the note goes on
next:   ldx bgq_head
        cpx bgq_tail
        beq idle                        ; queue empty
        jsr vera_save
        lda #<PSG_BGVOICE               ; port 0 at the voice registers,
        sta VERA_ADDR_L                 ; incrementing
        lda #>PSG_BGVOICE
        sta VERA_ADDR_M
        lda #$11                        ; bit 16 of the address, increment 1
        sta VERA_ADDR_H
        lda bgq_lo,x                    ; frequency word
        sta VERA_DATA0
        lda bgq_hi,x
        sta VERA_DATA0
        lda bgq_vol,x                   ; speakers + volume (0: a rest)
        sta VERA_DATA0
        lda #$3F                        ; square wave, 50% pulse
        sta VERA_DATA0
        jsr vera_restore
        lda bgq_tl,x                    ; play for this many ticks
        sta bg_ticks
        lda bgq_th,x
        sta bg_ticks+1
        lda #1
        sta bg_busy
        inx                             ; entry used: hand it back to C
        txa
        and #QMASK
        sta bgq_head
done:   rts
idle:   lda bg_busy
        beq done                        ; already silent
        jsr vera_save
        lda #<(PSG_BGVOICE+2)           ; register 2: volume 0, speakers off
        sta VERA_ADDR_L
        lda #>(PSG_BGVOICE+2)
        sta VERA_ADDR_M
        lda #$01                        ; bit 16, no increment
        sta VERA_ADDR_H
        stz VERA_DATA0
        jsr vera_restore
        stz bg_busy
        rts
