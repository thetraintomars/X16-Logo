; tasks.s — the example's one task: counts frames. Part of x16-kit (MIT
; licence; see ../README.md). Resident, as the program is all resident.

        .section .bss.tasks,"aw",@nobits
        .globl frames
frames: .zero 2                 ; frames counted since vs_install

        .section .text.tasks,"ax",@progbits

; one frame (x16-kit/vsync calls this on VSYNC only)
        .globl vs_tasks
vs_tasks:
        inc frames
        bne 1f
        inc frames+1
1:      rts

; before the first frame (vs_install, interrupts off)
        .globl vs_tasks_reset
vs_tasks_reset:
        stz frames
        stz frames+1
        rts
