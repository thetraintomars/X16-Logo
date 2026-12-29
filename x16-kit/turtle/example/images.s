; images.s — the turtle's sprite images for example/flock.c (resident
; here; a program would rather keep them in a RAM bank). Part of x16-kit
; (MIT licence; see ../README.md).
        .section .rodata.turtle_images,"a",@progbits
        .globl turtle_images
turtle_images:
        .incbin "sprites/TURTLES.BIN"
