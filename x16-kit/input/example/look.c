/* look.c — input's X16 example: the mouse turned on, sampled by the 60
   Hz task, read; the joysticks read (look.h), which must print what the
   host test does (test/test_input.c). Part of x16-kit (MIT licence; see
   ../README.md). Everything resident. Run under x16-kit/emutest's
   emutest.sh. */
#include <cbm.h>
#include <cx16.h>

#include "../../emutest/emutest.h"
#include "look.h"
#include "vsync.h"

static void wait_frames(uint8_t n)
{
    while (n--) {
        uint8_t t = (uint8_t)cx16_k_rdtim();
        while ((uint8_t)cx16_k_rdtim() == t)
            ;
    }
}

int main(void)
{
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    emutest_begin();
    look();
    vs_remove();
    emutest_report();
    emutest_end();
    return 0;
}
