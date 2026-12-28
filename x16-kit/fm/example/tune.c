/* tune.c — fm's X16 example: plays a few notes through the ROM's player,
   then queues three for the 60 Hz task and watches the queue (tune.h).
   Part of x16-kit (MIT licence; see ../README.md). Everything resident.
   Run under x16-kit/emutest's emutest.sh. */
#include <cbm.h>
#include <cx16.h>

#include "../../emutest/emutest.h"
#include "tune.h"
#include "vsync.h"

static void wait(uint16_t ticks)
{
    uint16_t start = (uint16_t)cx16_k_rdtim();
    while ((uint16_t)((uint16_t)cx16_k_rdtim() - start) < ticks)
        ;
}

int main(void)
{
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    emutest_begin();
    tune();
    vs_remove();
    emutest_report();
    emutest_end();
    return 0;
}
