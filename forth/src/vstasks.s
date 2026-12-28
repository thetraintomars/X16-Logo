; vstasks.s — X16 Forth's 60 Hz tasks, on x16-kit/vsync's dispatcher
; (its vsync.S has the rules for a task). All of them are the sound
; words': x16-kit/psg's in bank 7 and x16-kit/fm's in bank 8
; (psg_config.h, fm_config.h). The dispatcher is installed by the first sound word
; that needs it (BGTONE, BGPLAY, a NOTE ...) and removed at the end
; (main.c stop_sound).

RAM_BANK    = $00
PSG_BANK    = 7                 ; forth.h SYS7_BANK
FM_BANK     = 8                 ; SYS8_BANK

        .section .text.vstasks,"ax",@progbits
        .globl vs_tasks, vs_tasks_reset

; One frame (on VSYNC only; the dispatcher puts the interrupted
; program's bank back after): BGTONE's queue, BGPLAY's, the PSG voices,
; the FM voices.
vs_tasks:
        jsr snd_task            ; x16-kit/psg (resident)
        lda #PSG_BANK
        sta RAM_BANK
        jsr psgv_task
        lda #FM_BANK
        sta RAM_BANK
        jsr fm_task             ; x16-kit/fm
        jmp fmv_task            ; its rts returns

; The queues empty, from vs_install (interrupts off), which may be
; called from any bank: that bank is put back after.
vs_tasks_reset:
        lda RAM_BANK
        pha
        jsr snd_task_reset      ; (resident)
        lda #FM_BANK
        sta RAM_BANK
        jsr fm_task_reset
        pla
        sta RAM_BANK
        rts
