; vstasks.s — X16 Logo's 60 Hz tasks, on x16-kit/vsync's dispatcher
; (its vsync.S has the rules for a task; Logo's settings for it are
; src/vsync_config.h). The dispatcher calls vs_tasks on each VSYNC, with
; the interrupted program's bank saved, and vs_tasks_reset once, when it
; is installed.
;
; The tasks, in the order they run. In code bank 11 (BANK_VSYNC in
; src/core/bank.h), called by vs_tick:
;   mouse_task  x16-kit/input position, buttons and the last click,
;                           when ms_on is set (the first mouse primitive)
;   snd_task    x16-kit/psg the BGTONE queue on PSG voice 14 (always run:
;                           it returns at once when nothing is queued)
;   fm_task     x16-kit/fm  BGPLAY's FM notes
; then each in its own bank, which vs_tasks maps first:
;   song_task   x16-kit/song the song playing (PLAYSONG ...), in bank
;                           23 with its patterns: hands its notes to
;                           voice_task through golden RAM (2026-12-23)
;   voice_task  voiceirq.s  the song's notes, its drum kit and the
;                           sound engine's voices (NOTE ...), all
;                           x16-kit's, in bank 22 with their state
;   motion_task motion.s    turtles moving by themselves (SETSPEED ...)
;                           and WHEN's checks; in RAM bank 5 with its
;                           table (see motion.s)
;
; It is installed (vs_install, bank 11) by the first user - the first
; BGTONE (x16-kit/psg snd_bg_add) or mouse primitive (x16-kit/input
; mouse_on) -
; and removed at exit (sound.c snd_shutdown_x16). It stays installed
; once installed: with no task on, a frame costs ~50 cycles.

RAM_BANK    = $00
BANK_VSYNC  = 11                ; must match src/core/bank.h
BANK_VOICES = 22                ; src/core/bank.h
BANK_SONG   = 23
MOTION_BANK = 5                 ; services/motion.h
MOD_SOUND   = 1                 ; core/module.h
mod_out     = $045B             ; the modules left out (core/module.h)

; ---- resident ----------------------------------------------------------

        .section .text.vstasks,"ax",@progbits

; One frame's tasks, from the dispatcher (on VSYNC only): bank 11's,
; then the song and the voices unless the sound module is left out
; (its banks may be the heap's), then the motion task. The dispatcher
; puts the interrupted program's bank back after.
        .globl vs_tasks
vs_tasks:
        lda #BANK_VSYNC
        sta RAM_BANK
        jsr vs_tick
        lda mod_out
        and #MOD_SOUND
        bne 2f
        lda mt_waitonly         ; test builds: the song only while WAIT
        beq 1f                  ; (or TONE) waits, as the voices
        lda mt_inwait
        beq 3f
1:      lda #BANK_SONG          ; the song: bank 23, before the voices
        sta RAM_BANK            ; that play its notes
        jsr song_task           ; x16-kit/song
3:
        lda #BANK_VOICES        ; the sound engine's voices: bank 22
        sta RAM_BANK
        jsr voice_task
2:      lda #MOTION_BANK        ; the motion task and its table: bank 5
        sta RAM_BANK
        jmp motion_task         ; its rts returns

; ---- code bank 11 --------------------------------------------------------

        .section .bank11.text.vstasks,"ax",@progbits

; The tasks' state made ready (vs_install, interrupts off): snd_task's
; and fm_task's queues empty, nothing playing; mouse_task with no press
; remembered (it stays off until mouse_on).
        .globl vs_tasks_reset
vs_tasks_reset:
        jsr snd_task_reset      ; x16-kit/psg
        jsr fm_task_reset       ; x16-kit/fm
        jmp mouse_task_reset

; bank 11's tasks
vs_tick:
        jsr mouse_task          ; first, so a click's position is this
                                ; frame's (it returns at once if off)
        jsr snd_task
        jmp fm_task             ; BGPLAY (x16-kit/fm); its rts returns
