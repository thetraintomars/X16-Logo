/* fm_task.S — the FM queue, a 60 Hz task (x16-kit/vsync, whose rules it
   keeps): plays the queued YM2151 key codes on FM_BG_CHANNEL. Part of
   x16-kit (MIT licence; see README.md). From X16 Logo's x16/sndirq.s.
   The queue (fm.c's fmq_*: a ring of FM_BG_QUEUE) is in FM_BANK, which
   the program maps before calling fm_task. The same pattern as psg's
   queue; a note is let go on its last tick, so the next one, even the
   same pitch, starts afresh. Writes go straight to the chip: the ROM's
   own ym_write turns interrupts off around each write, so this cannot
   land between its register and data bytes. Uses A and X. */
#include "fm_place.h"
#define FM_TSECT_(b) .bank##b.text.fm_task
#define FM_TSECT(b) FM_TSECT_(b)
#if !defined(FM_TASK_SECTION)
#if defined(FM_BANK)
#define FM_TASK_SECTION FM_TSECT(FM_BANK)
#else
#define FM_TASK_SECTION .text.fm_task
#endif
#endif

YM_REG      = $9F40
YM_DATA     = $9F41             ; status when read: bit 7 busy
FM_CH       = FM_BG_CHANNEL
FMQMASK     = FM_BG_QUEUE - 1
        .globl fm_task, fm_keyoff

        .section FM_TASK_SECTION,"ax",@progbits

/* fm_task_reset: an empty queue, nothing playing (vs_tasks_reset, with
   interrupts off). Uses nothing but memory. */
        .globl fm_task_reset
fm_task_reset:
        stz fmq_head
        stz fmq_tail
        stz fm_ticks
        stz fm_ticks+1
        stz fm_busy
        rts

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

/* fm_keyoff: let go of the queue note (also from C, interrupts off).
   Uses A and X. */
fm_keyoff:
        lda #FM_CH
        ldx #$08
        ; fall through

/* ym_put: write A to YM2151 register X, once the chip is not busy. */
ym_put:
1:      bit YM_DATA
        bmi 1b
        stx YM_REG
        nop                     ; give the chip a moment between the two
        nop
        nop
        sta YM_DATA
        rts
