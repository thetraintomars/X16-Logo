/* tunes.h — what both song's host test (test/test_song.c) and its X16
   example (example/play.c) play, and the frame-by-frame sample whose
   sum both must print. Part of x16-kit (MIT licence; see ../README.md).
   wait_frame() waits a 60th: on the X16 by the KERNAL's clock, on a PC
   by ticking the song and the voices. */
#ifndef SONG_TUNES_H
#define SONG_TUNES_H

#include <stdio.h>

#include "fm.h"
#include "psg.h"
#include "song.h"

static void wait_frame(void);

#define PSG_C4 702 /* PSG frequency words */
#define PSG_E4 885
#define PSG_G4 1052
#define KC_C3 0x2E /* YM2151 key codes: C3 is code 14 of octave 2 */
#define KC_G3 0x3A

/* pattern "a": PSG voice 0 and FM voice 16 (channel 0), 8 steps, some
   with volumes of their own; "b": a kit track (drum 36 on PSG voice 2,
   drum 38 the ROM's FM drum) with voice 0 holding a note */
static const uint8_t need_b[8] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

static uint8_t make_patterns(void)
{
    static const uint16_t a0[8] = {PSG_C4, 0xFFFF, PSG_E4, 0xFFFF, PSG_G4, 0, PSG_E4, 0};
    static const uint8_t a0d[8] = {0, 0, 20, 0, 0, 0, 40, 0};
    static const uint8_t a1[8] = {KC_C3, 0xFF, 0xFF, 0xFF, KC_G3, 0xFF, 0, 0};
    uint8_t need[8] = {0};
    uint8_t s, e;
    e = song_begin("a", 1, 2, 8, true, need_b);
    if (e)
        return e;
    song_voice(0, 0);
    for (s = 0; s < 8; s++)
        song_step(0, (uint8_t)a0[s], (uint8_t)(a0[s] >> 8), a0d[s]);
    song_voice(1, 16);
    for (s = 0; s < 8; s++)
        song_step(1, a1[s], a1[s] == 0xFF ? 0xFF : (a1[s] ? 1 : 0), 0);
    song_end();
    /* drums 36 and 38: kit_need's bits 11 and 13 */
    need[1] = (uint8_t)(1 << 3 | 1 << 5);
    e = song_begin("b", 1, 2, 8, false, need);
    if (e)
        return e;
    song_voice(0, SONG_KIT_V);
    for (s = 0; s < 8; s++) /* kick, -, snare, -, kick, kick, snare, - */
        song_step(0, s == 2 || s == 6 ? 38 : (s == 0 || s == 4 || s == 5 ? 36 : 0xFF),
                  s == 1 || s == 3 || s == 7 ? 0xFF : 1, 0);
    song_voice(1, 0);
    for (s = 0; s < 8; s++)
        song_step(1, s ? 0xFF : (uint8_t)PSG_G4, s ? 0xFF : (uint8_t)(PSG_G4 >> 8), 0);
    song_end();
    return song_drums() ? 0 : 9;
}

/* one frame's sample: every PSG voice's level, and each FM voice's
   level if it sounds, weighted by its number */
static uint16_t sample(void)
{
    uint16_t s = 0;
    uint8_t v;
    for (v = 0; v < VOICES; v++)
        s = (uint16_t)(s + (uint16_t)voice_level(v) * (v + 1));
    for (v = 0; v < FM_VOICES; v++)
        if (fmv_busy(v))
            s = (uint16_t)(s + (fmv_level(v) + 1u) * (v + 17u));
    return s;
}

static void tunes(void)
{
    static const uint8_t list[2] = {0, 1};
    uint32_t sum = 0;
    uint16_t f = 0;
    uint8_t e;
    voice_shape(0, 63, 40, 0x0800, 0x0100, 0x0200);
    voice_shape(2, 50, 0, VOICE_NOW, 0x0400, VOICE_NOW); /* a drum's thud */
    fmv_instrument(0, 0);
    e = make_patterns();
    printf("patterns: %u, a %u b %u\n", e, song_find("a", 1), song_find("b", 1));
    printf("drum on a voice: %s\n", song_drum_map(36, 2, (uint8_t)300, 1) ? "yes" : "no");
    song_tempo(240);
    song_pool(list, 2);
    song_levels();
    wait_frame();
    song_play(list, 2, false);
    while (f < 400 && (sg_on || f < 10)) {
        wait_frame();
        sum = sum * 31 + sample();
        if (f == 12)
            printf("playing: %u beat %u\n", song_current(), song_beat());
        f++;
    }
    printf("ended after %u frames: %s\n", f, sg_on ? "no" : "yes");
    printf("levels %08lX sound %08lX\n", (unsigned long)sum, (unsigned long)snd_checksum());
}

#endif
