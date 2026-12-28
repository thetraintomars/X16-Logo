/* input_config.h — X16 Forth's settings for x16-kit/input (its
   input_place.h says what each means): the C side in bank 6 with the
   mouse and joystick words (sys6.c); the task and its state resident
   (the defaults). Read by the assembler too: only #defines. */
#if defined(__mos__)
#define INPUT_BANK 6
#endif
