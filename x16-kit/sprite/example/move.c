/* move.c — sprite's motion example on the X16: move.h, with the task's
   frames run by hand (sprite_motion.S) and the sprites read back from
   VERA, which must print what the host test does (test/test_motion.c).
   Part of x16-kit (MIT licence; see ../README.md). Everything resident. */
#include <cbm.h>
#include <cx16.h>

#include "../../emutest/emutest.h"
#include "move.h"

int main(void)
{
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    emutest_begin();
    move();
    emutest_report();
    emutest_end();
    return 0;
}
