/* sprite_task.S — VERA's sprite collisions, gathered: a 60 Hz task
   (x16-kit/vsync, whose rules it keeps). Each frame VERA ANDs the
   collision masks of every two sprites whose pixels overlap and puts
   the OR of those in its interrupt status (ISR bits 7-4, with SPRCOL,
   bit 2, set; it sets them again every frame the sprites still overlap,
   whether or not that interrupt is enabled). The task ORs them into
   spr_hits (bits 0-3) and clears SPRCOL; sprite_hits (sprite.c) reads
   and takes them. Part of x16-kit (MIT licence; see README.md).
   Settings: sprite_place.h (SPRITE_TASK_SECTION). Uses A; keeps X, Y. */
#include "sprite_place.h"
#if !defined(SPRITE_TASK_SECTION)
#define SPRITE_TASK_SECTION .text.sprite_task
#endif

VERA_ISR    = $9F27
SPRCOL      = $04

        .section .bss.sprite_hits,"aw",@nobits
        .globl spr_hits
spr_hits:   .zero 1             ; the masks that collided, since taken

        .section SPRITE_TASK_SECTION,"ax",@progbits
        .globl sprite_task
sprite_task:
        lda VERA_ISR
        and #SPRCOL
        beq 9f                  ; no collision this frame
        lda VERA_ISR            ; bits 7-4: the masks
        lsr
        lsr
        lsr
        lsr
        ora spr_hits
        sta spr_hits
        lda #SPRCOL             ; cleared (a 1 written clears it)
        sta VERA_ISR
9:      rts
