/* input_place.h — input's settings, from the program's input_config.h
   (C and, through the C preprocessor, input_task.S). Part of x16-kit
   (MIT licence; see README.md).

     INPUT_BANK          the bank of input.c (resident if not defined)
     INPUT_ON_BANK       the bank of mouse_on and mouse_off alone
                         (default INPUT_BANK): a program short of room
                         may put them with vs_install
     INPUT_TASK_SECTION  where input_task.S goes (default resident): with
                         the program's vs_tasks, which calls mouse_task
     INPUT_STATE         a low-RAM address for the mouse's 12 bytes, as
                         the task and C both read them (else reserved in
                         .bss): ms_on +0, ms_x +1 (2), ms_y +3 (2), ms_b
                         +5, the buttons last frame +6, ms_click +7, ms_cx
                         +8 (2), ms_cy +10 (2)
     INPUT_CLICKS        a low-RAM address for ms_clicks, the presses so
                         far (else reserved in .bss)
     INPUT_ON_START()    called as the mouse is turned on (default
                         vs_install(): the task samples it)
   Read by the assembler too: only #defines (or C under
   !__ASSEMBLER__). */
#ifndef INPUT_PLACE_H
#define INPUT_PLACE_H

#if defined(__has_include)
#if __has_include("input_config.h")
#include "input_config.h"
#endif
#endif

#if !defined(INPUT_ON_START)
#define INPUT_ON_START() vs_install()
#endif

#define INPUT_STR_(x) #x
#define INPUT_STR(x) INPUT_STR_(x)
#define INPUT_PRAGMA_(b)                                                      \
    _Pragma(INPUT_STR(clang section text = INPUT_STR(.bank##b.text) rodata = INPUT_STR(.bank##b.rodata)))
#define INPUT_PLACE(b) INPUT_PRAGMA_(b)
#define INPUT_TEXT_(b) __attribute__((section(INPUT_STR(.bank##b.text.input_on))))
#define INPUT_TEXT(b) INPUT_TEXT_(b)

#endif
