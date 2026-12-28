/* test_psg.c — psg's host test: sounds.h's tones on a PC (psg_host.c),
   whose checksum must be what the X16 prints (example/tests/beep.expected,
   test.sh compares), and the queue played a tick at a time. Part of
   x16-kit (MIT licence; see ../README.md).
   cc -I.. -DPSG_CHECKSUM -o test_psg test_psg.c ../psg_host.c && ./test_psg */
#include <stdio.h>

#include "../example/sounds.h"
#include "psg.h"

int main(void)
{
    int t;
    sounds();
    printf("tones: %08lX\n", (unsigned long)snd_checksum());
    printf("idle before: %s\n", snd_bg_busy() ? "no" : "yes");
    snd_bg_add(440, 5);
    snd_bg_add(0, 5);
    snd_bg_add(660, 5);
    printf("busy after adding: %s\n", snd_bg_busy() ? "yes" : "no");
    for (t = 0; t < 30; t++)
        psg_host_tick();
    printf("done after 30 ticks: %s\n", snd_bg_busy() ? "no" : "yes");
    snd_bg_add(330, 200);
    psg_bg_quiet();
    printf("quiet empties it: %s\n", snd_bg_busy() ? "no" : "yes");
    {   /* the voices: the notes, then a frame of psgv_task at a time */
        uint32_t sum = 0;
        uint16_t f;
        voice_frame(0);
        for (f = 1; f <= VOICE_FRAMES; f++) {
            psgv_host_tick();
            sum = sum * 31 + voice_sample();
            voice_frame(f);
        }
        printf("voices: %08lX levels %08lX\n", (unsigned long)snd_checksum(), (unsigned long)sum);
        printf("all free after: %s\n", psgv_any() ? "no" : "yes");
    }
    return 0;
}
