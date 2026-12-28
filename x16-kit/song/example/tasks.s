; tasks.s — the example's 60 Hz tasks (x16-kit/vsync): the song, its
; notes on the voices, the PSG voices, the FM voices (all resident, so
; no bank to map). Part of x16-kit (MIT licence; see ../README.md).
        .section .text.tasks,"ax",@progbits
        .globl vs_tasks, vs_tasks_reset
vs_tasks:
        jsr song_task
        jsr song_events
        jsr psgv_task
        jmp fmv_task
vs_tasks_reset:
        rts
