/* count.c — x16-kit/vsync's example: a task that counts frames (tasks.s)
   runs once each VSYNC, so after about a second by the KERNAL's clock
   (its jiffies, also counted on VSYNC) the two agree. Part of x16-kit
   (MIT licence; see ../README.md). Everything resident (no
   vsync_config.h). Run under x16-kit/emutest's emutest.sh. */
#include <cbm.h>
#include <cx16.h>
#include <stdio.h>

#include "../../emutest/emutest.h"
#include "vsync.h"

extern volatile uint16_t frames;

static uint16_t jiffies(void)
{
    return (uint16_t)cx16_k_rdtim();
}

int main(void)
{
    uint16_t start, j, f;
    int16_t diff;
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    emutest_begin();
    vs_install();
    vs_install(); /* a second call does nothing */
    start = jiffies();
    while ((uint16_t)(jiffies() - start) < 60)
        ;
    f = frames;
    j = (uint16_t)(jiffies() - start);
    diff = (int16_t)(f - j);
    printf("installed: %u\n", vs_on);
    printf("frames and jiffies agree: %s\n", diff >= -1 && diff <= 1 ? "yes" : "no");
    vs_remove();
    f = frames;
    start = jiffies();
    while ((uint16_t)(jiffies() - start) < 10)
        ;
    printf("removed: %u, counting stopped: %s\n", vs_on, frames == f ? "yes" : "no");
    emutest_report();
    emutest_end();
    return 0;
}
