/* sprite_config.h — X16 Forth's settings for x16-kit/sprite (its
   sprite_place.h and sprite_motion.h say what each means). The sprite
   words (sys16.c) are in bank 16 (SYS16_BANK) with the motion's C, table
   and 60 Hz task and the moving turtles (tmotion.c), so nothing there
   maps a bank; vstasks.s maps 16 for the tasks. Images in the VRAM X16 Logo keeps
   for its editor's screen (Forth has none): $14400-$183FF, 16 KB (64
   16x16 images of 256 colours). Read by the assembler too: only
   #defines. */
#define SPRITE_VRAM_FIRST 0x14400UL
#define SPRITE_VRAM_END 0x18400UL
#define SPRITE_TASK_SECTION .bank16.text.sprite_task

/* motion: sprites 1-32 (slot i is sprite i + 1), placed by their top
   left, each with its size (the edges keep the whole sprite on), y down
   from the top left; BOUNCE too */
#define SPRITE_MOTION_N 32
#define SPRITE_MOTION_FIRST 1
#define SPRITE_MOTION_SIZED 1
#define SPRITE_MOTION_C_BANK 16
#define SPRITE_MOTION_SECTION .bank16.text.sprite_motion
#define SPRITE_MOTION_TASK_SECTION .bank16.text.sprite_motion_task
#define SPRITE_MOTION_DATA_SECTION .bank16.data.sprite_motion

/* the moving turtles' trails (tmotion.c): their places noted across
   WRAP's edges, and the task marks a pen-down turtle's trail as due */
#define SPRITE_MOTION_WRAP_NOTES 1
#if defined(__ASSEMBLER__)
#define SPRITE_MOTION_MOVED 1
.macro sprite_motion_moved
        lda FLAGS,x
        and #$04                /* tmotion.c FM_PEN */
        beq 9f
        lda FLAGS,x
        ora #$10                /* FM_DUE */
        sta FLAGS,x
        lda #1
        sta forth_trail_any     /* (resident) */
9:
.endm
#endif
