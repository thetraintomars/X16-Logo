; tasks.s — the example's 60 Hz tasks (x16-kit/vsync): the mouse (all
; resident, so no bank to map). Part of x16-kit (MIT licence; see
; ../README.md).
        .section .text.tasks,"ax",@progbits
        .globl vs_tasks, vs_tasks_reset
vs_tasks:
        jmp mouse_task
vs_tasks_reset:
        jmp mouse_task_reset
