/* beep.c — psg's X16 example: plays sounds.h's tones and prints their
   checksum, which must be the host test's (test/test_psg.c); then queues
   three notes for the 60 Hz task to play, and sees the queue busy, then
   done; then plays notes on the voices, whose levels frame by frame
   (psgv_task's) must be the host model's. Part of x16-kit (MIT licence; see ../README.md). Everything
   resident; built with -DPSG_CHECKSUM. Run under x16-kit/emutest's
   emutest.sh. */
#include <cbm.h>
#include <cx16.h>
#include <stdio.h>

#include "../../emutest/emutest.h"
#include "psg.h"
#include "sounds.h"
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
    sounds();
    printf("tones: %08lX\n", (unsigned long)snd_checksum());
    printf("idle before: %s\n", snd_bg_busy() ? "no" : "yes");
    snd_bg_add(440, 5);
    snd_bg_add(0, 5); /* a rest */
    snd_bg_add(660, 5);
    printf("busy after adding: %s\n", snd_bg_busy() ? "yes" : "no");
    wait(30);
    printf("done after 30 ticks: %s\n", snd_bg_busy() ? "no" : "yes");
    snd_bg_add(330, 200);
    psg_bg_quiet();
    printf("quiet empties it: %s\n", snd_bg_busy() ? "no" : "yes");
    {   /* the voices: started just after a frame, then sampled as each
           frame's task has run (the KERNAL's clock ticks after it) */
        uint32_t sum = 0;
        uint16_t f;
        wait(1);
        voice_frame(0);
        for (f = 1; f <= VOICE_FRAMES; f++) {
            wait(1);
            sum = sum * 31 + voice_sample();
            voice_frame(f);
        }
        printf("voices: %08lX levels %08lX\n", (unsigned long)snd_checksum(), (unsigned long)sum);
        printf("all free after: %s\n", psgv_any() ? "no" : "yes");
    }
    vs_remove();
    emutest_report();
    emutest_end();
    return 0;
}
