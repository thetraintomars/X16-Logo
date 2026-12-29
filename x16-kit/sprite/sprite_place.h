/* sprite_place.h — sprite's settings, from the program's sprite_config.h.
   Part of x16-kit (MIT licence; see README.md).

     SPRITE_VRAM_FIRST, SPRITE_VRAM_END  the VRAM the program sets aside
                        for images sprite_alloc hands out (32-byte
                        aligned; END is one past the last byte); none if
                        not defined
     SPRITE_TASK_SECTION  where sprite_task.S goes (default resident), with
                        the program's vs_tasks, which calls sprite_task
   The code is resident (sprite_load_bank switches RAM banks; the rest
   is small). Read by the assembler too: only #defines. */
#ifndef SPRITE_PLACE_H
#define SPRITE_PLACE_H

#if defined(__has_include)
#if __has_include("sprite_config.h")
#include "sprite_config.h"
#endif
#endif

#endif
