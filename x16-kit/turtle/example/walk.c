/* walk.c — turtle's X16 example: drawings.h's pictures, drawn by the
   turtle in both modes, each one's checksum printed, which must be what
   the host test prints (test/test_turtle.c). Part of x16-kit (MIT
   licence; see ../README.md). Everything resident. gfx's 320x240 is the
   KERNAL's screen mode $80, so it is set first. */
#include <cbm.h>
#include <cx16.h>

#include "../../emutest/emutest.h"
#include "drawings.h"

int main(void)
{
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    cx16_k_screen_mode_set(0x80);
    emutest_begin();
    drawings();
    emutest_report();
    emutest_end();
    cx16_k_screen_mode_set(0x00);
    return 0;
}
