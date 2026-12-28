/* input_config.h — X16 Logo's settings for x16-kit/input (its
   input_place.h says what each means): the C side in code bank 15
   (BANK_INPUT) with the input primitives (prims/input.c), but mouse_on
   in bank 11 (BANK_SOUND), as before, reached through x16/sound.c's FAR
   stub (each bank had room for only one half); the task with the other
   bank 11 tasks, the mouse's state and its press count in
   golden RAM as before (core/memmap.h: $0470, and $0490 for WHEN
   [click]), the dispatcher started by vs_start (x16/sound.c). Read by assembly too: only #defines (C declarations
   under !__ASSEMBLER__). */
#if defined(HAL_X16) && !defined(LOGO_SELFTEST)
#define INPUT_BANK 15
#define INPUT_ON_BANK 11
#endif
#define INPUT_TASK_SECTION .bank11.text.mouseirq
#define INPUT_STATE 0x0470
#define INPUT_CLICKS 0x0490
#define INPUT_ON_START() vs_start()
#if !defined(__ASSEMBLER__)
void vs_start(void);
#endif
