; tasks.s — the example's 60 Hz tasks (x16-kit/vsync): fm's queue (its
; data is resident here, as the example sets no FM_BANK). Part of
; x16-kit (MIT licence; see ../README.md).
        .section .text.tasks,"ax",@progbits
        .globl vs_tasks, vs_tasks_reset
vs_tasks:
        jmp fm_task
vs_tasks_reset:
        jmp fm_task_reset
