; vstasks.s — X16 Forth's 60 Hz tasks, on x16-kit/vsync's dispatcher
; (its vsync.S has the rules for a task): the mouse (x16-kit/input,
; resident), then the sound words': x16-kit/psg's queue (resident) and x16-kit/fm's (bank 8), the
; song (x16-kit/song, bank 10), then its notes and the voices (bank 7),
; then the sprites (x16-kit/sprite, bank 13): psg_config.h, fm_config.h,
; song_config.h, sprite_config.h. The dispatcher is installed
; by the first word that needs it (a mouse word, BGTONE, BGPLAY, a
; NOTE, a song ...) and removed at the end (main.c stop_tasks).

RAM_BANK    = $00
VOICE_BANK  = 7                 ; forth.h
SND_BANK    = 8                 ; SYS8_BANK
SONG_BANK   = 10                ; SONG_PLAYER_BANK
SPRITE_BANK = 13                ; SYS13_BANK (sprite_config.h)

        .section .text.vstasks,"ax",@progbits
        .globl vs_tasks, vs_tasks_reset

; One frame (on VSYNC only; the dispatcher puts the interrupted
; program's bank back after).
vs_tasks:
        jsr mouse_task          ; x16-kit/input: the mouse (resident)
        jsr snd_task            ; BGTONE's queue (resident)
        lda #SND_BANK
        sta RAM_BANK
        jsr fm_task             ; BGPLAY's queue
        lda #SONG_BANK
        sta RAM_BANK
        jsr song_task           ; the song: its notes into the mailbox
        lda #VOICE_BANK
        sta RAM_BANK
        jsr song_events         ; the mailbox's notes, the drum kit
        jsr psgv_task           ; the PSG voices
        jsr fmv_task            ; the FM voices
        lda #SPRITE_BANK        ; x16-kit/sprite: VERA's collisions, then
        sta RAM_BANK            ; the moving sprites (their table is in
        jsr sprite_task         ; bank 13 too)
        jmp sprite_motion_task  ; (its rts returns)

; The queues empty, from vs_install (interrupts off), which may be
; called from any bank: that bank is put back after.
vs_tasks_reset:
        lda RAM_BANK
        pha
        jsr mouse_task_reset    ; (resident)
        jsr snd_task_reset
        lda #SND_BANK
        sta RAM_BANK
        jsr fm_task_reset
        pla
        sta RAM_BANK
        rts
