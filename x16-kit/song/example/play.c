/* play.c — song's X16 example: two patterns (PSG and FM notes, a drum
   kit) played by the 60 Hz tasks, their voices' levels summed frame by
   frame (tunes.h), which must be the host test's (test/test_song.c).
   Part of x16-kit (MIT licence; see ../README.md). Everything resident;
   built with -DPSG_CHECKSUM -DFM_CHECKSUM. Run under x16-kit/emutest's
   emutest.sh. */
#include <cbm.h>
#include <cx16.h>

#include "../../emutest/emutest.h"
#include "tunes.h"
#include "vsync.h"

/* a frame: the next tick of the KERNAL's clock, which comes after the
   tasks have run */
static void wait_frame(void)
{
    uint8_t t = (uint8_t)cx16_k_rdtim();
    while ((uint8_t)cx16_k_rdtim() == t)
        ;
}

int main(void)
{
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    emutest_begin();
    tunes();
    psgv_quiet();
    fmv_quiet();
    vs_remove();
    emutest_report();
    emutest_end();
    return 0;
}
