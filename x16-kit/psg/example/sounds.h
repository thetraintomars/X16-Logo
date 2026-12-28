/* sounds.h — what both psg's host test (test/test_psg.c) and its X16
   example (example/beep.c) play, so their checksums must agree. Part of
   x16-kit (MIT licence; see ../README.md). */
#ifndef PSG_SOUNDS_H
#define PSG_SOUNDS_H

#include "psg.h"

static void sounds(void)
{
    uint8_t v;
    for (v = 0; v < SND_VOICES; v++)
        snd_tone(v, (uint16_t)(220 + 37 * v), (uint8_t)(v * 4));
    snd_tone(3, 24411, 63); /* the highest */
    snd_tone(16, 440, 63);  /* no such voice: nothing */
    snd_off(3);
    snd_off(20);
    snd_all_off();
}

#endif
