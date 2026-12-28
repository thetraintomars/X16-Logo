; voiceirq.s — X16 Logo's voices' 60 Hz task (code bank 22,
; BANK_VOICES): vsync's vs_tasks (vstasks.s) calls voice_task with bank
; 22 mapped, interrupts off, after the song player (x16-kit/song's
; song_task, bank 23) has put this frame's notes in the mailbox; the
; rules for tasks are in x16-kit/vsync. It runs x16-kit's tasks in this
; bank, which play the song's notes and its drum kit (song_events,
; x16-kit/song), step the PSG voices' envelopes (psgv_task, x16-kit/psg)
; and time the FM voices' notes (fmv_task, x16-kit/fm); their state is
; the kits', in this bank too (src/song_config.h, src/psg_config.h,
; src/fm_config.h).
;
; Uses A and X; keeps Y.

        .section .bank22.text.voiceirq,"ax",@progbits
        .globl voice_task
voice_task:
        lda mt_waitonly         ; test builds: only while WAIT (or TONE)
        beq 1f                  ; waits, as the motion task (motion.s),
        lda mt_inwait           ; so a test's levels don't depend on
        bne 1f                  ; timing, and agree with the host's
        rts
1:      jsr song_events         ; x16-kit/song: the song's notes, first
        jsr psgv_task           ; x16-kit/psg: the PSG voices
        jmp fmv_task            ; x16-kit/fm: the FM voices (its rts returns)
