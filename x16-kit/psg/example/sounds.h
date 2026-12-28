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

/* the voices: what happens at frame f of VOICE_FRAMES (0: before the
   first). Envelopes of every kind, a timed note, a held one let go, a
   jump (VOICE_NOW), noise, and a note restarted while it sounds. */
#define VOICE_FRAMES 280 /* until every note has ended */
static void voice_frame(uint16_t f)
{
    switch (f) {
    case 0:
        voice_shape(0, 63, 40, 0x0400, 0x0080, 0x0100); /* slow attack, decay */
        voice_start(0, SND_FREQ_WORD(440), 60);
        voice_shape(1, 50, 50, VOICE_NOW, VOICE_NOW, 0x0040); /* a jump, slow release */
        voice_wave(1, VOICE_SAW, 0);
        voice_start(1, SND_FREQ_WORD(330), 0); /* held */
        voice_wave(2, VOICE_TRIANGLE, 0);
        voice_pan(2, VOICE_LEFT);
        voice_start(2, SND_FREQ_WORD(550), 10); /* every rate VOICE_NOW */
        voice_shape(3, 30, 10, 0x0300, 0x0200, VOICE_NOW);
        voice_wave(3, VOICE_NOISE, 0);
        voice_start(3, SND_FREQ_WORD(2000), 45);
        break;
    case 30:
        voice_wave(0, VOICE_PULSE, 20); /* the note playing changes */
        break;
    case 50:
        voice_release(1);
        voice_start(3, SND_FREQ_WORD(1000), 20); /* again, while it sounds */
        break;
    case 100:
        voice_shape(15, 63, 63, 0x0100, VOICE_NOW, 0x0100);
        voice_start(15, SND_FREQ_WORD(220), 30);
        break;
    }
}

/* one frame's sample: every voice's level, weighted by its number */
static uint16_t voice_sample(void)
{
    uint16_t s = 0;
    uint8_t v;
    for (v = 0; v < VOICES; v++)
        s = (uint16_t)(s + (uint16_t)voice_level(v) * (v + 1));
    return s;
}

#endif
