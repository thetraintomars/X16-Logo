/* show.c — sprite's X16 example: show.h, the attributes and images read
   back from VERA, which must be what the host test prints
   (test/test_sprite.c). Part of x16-kit (MIT licence; see ../README.md).
   Everything resident. */
#include <cbm.h>
#include <cx16.h>

#include "../../emutest/emutest.h"
#include "show.h"
#include "vsync.h"

/* a frame: the next tick of the KERNAL's clock, after the 60 Hz task */
static void wait_frame(void)
{
    uint8_t t = (uint8_t)cx16_k_rdtim();
    while ((uint8_t)cx16_k_rdtim() == t)
        ;
}

static uint8_t vram_byte(uint32_t a)
{
    VERA.control = 0;
    VERA.address = (uint16_t)a;
    VERA.address_hi = (uint8_t)((a >> 16) & 1);
    return VERA.data0;
}

int main(void)
{
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    emutest_begin();
    vs_install(); /* the 60 Hz task gathers VERA's collisions (tasks.s) */
    show();
    vs_remove();
    emutest_report();
    emutest_end();
    return 0;
}
