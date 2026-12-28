/* tune.h — what both fm's host test (test/test_fm.c) and its X16 example
   (example/tune.c) do, and the lines both must print. Part of x16-kit
   (MIT licence; see ../README.md). wait(t) waits t 60ths: on the X16 by
   the KERNAL's clock, on a PC by ticking the queue and the voices.
   Built with -DFM_CHECKSUM: the voices' notes and the LFO's registers
   are summed (by snd_sum_byte, below: a program with x16-kit/psg has
   psg's), on the X16 as the ROM wrote them. */
#ifndef FM_TUNE_H
#define FM_TUNE_H

#include <stdio.h>
#include <string.h>

#include "fm.h"

static void wait(uint16_t ticks);

#if defined(FM_CHECKSUM)
static uint16_t sum1, sum2;
void snd_sum_byte(uint8_t b)
{
    sum1 = (uint16_t)(sum1 + b);
    sum2 = (uint16_t)(sum2 + sum1);
}
#endif

/* an instrument of the program's own: a soft organ of sorts (ROM patch
   format: $20, $38, then $40-$F8 for M1 M2 C1 C2) */
static const uint8_t organ[FM_PATCH_BYTES] = {
    0xC7, 0x00,             /* both speakers, connection 7: all carriers */
    0x01, 0x02, 0x04, 0x08, /* DT1/MUL */
    0x20, 0x24, 0x28, 0x2C, /* TL */
    0x1F, 0x1F, 0x1F, 0x1F, /* KS/AR */
    0x05, 0x05, 0x05, 0x05, /* AMS-EN/D1R */
    0x00, 0x00, 0x00, 0x00, /* DT2/D2R */
    0x1F, 0x1F, 0x1F, 0x1F, /* D1L/RR */
};

/* the voices at frame f of FMV_FRAMES (0: before the first) */
#define FMV_FRAMES 60
static void fmv_frame(uint8_t f)
{
    switch (f) {
    case 0:
        fmv_instrument(0, 0); /* piano */
        fmv_volume(0, 50);
        fmv_start(0, 60, 0, 20); /* middle C for 20 ticks */
        fmv_instrument(1, 11);
        fmv_pan(1, 0x40);
        fmv_start(1, 69, 32, 0); /* A, a half semitone sharp, held */
        memcpy(fmv_own, organ, FM_PATCH_BYTES);
        fmv_own_load(2);
        fmv_start(2, 48, 10, 40);
        fmv_start(3, FM_MIDI_HI, 63, 5); /* the highest */
        fmv_lfo(FMV_WOBBLE, 5, 2);
        fmv_lfo(FMV_VIBRATO, 1, 3);
        fmv_lfo(FMV_TREMOLO, 2, 2);
        break;
    case 10:
        fmv_volume(2, 0); /* silent, still sounding */
        break;
    case 30:
        fmv_release(1);
        fmv_start(4, FM_MIDI_LO, 0, 0);
        break;
    case 50:
        fmv_quiet();
        break;
    }
}

/* one frame's sample: each voice busy, and its level */
static uint16_t fmv_sample(void)
{
    uint16_t s = 0;
    uint8_t ch;
    for (ch = 0; ch < FM_VOICES; ch++)
        if (fmv_busy(ch))
            s = (uint16_t)(s + (fmv_level(ch) + 1u) * (ch + 1u));
    return s;
}

static void tune(void)
{
    char *t = fm_text();
    fm_patch(0, 0); /* the ROM's piano */
    strcpy(t, "T240 O4 L16 C D E");
    fm_play_text(0, (uint8_t)strlen(t));
    printf("played\n");
    printf("idle before: %s\n", fm_bg_busy() ? "no" : "yes");
    fm_bg_patch(11);
    fm_bg_add(0x4E, 5); /* C, octave 4 */
    fm_bg_add(FM_REST, 5);
    fm_bg_add(0x52, 5); /* E */
    printf("busy after adding: %s\n", fm_bg_busy() ? "yes" : "no");
    wait(30);
    printf("done after 30 ticks: %s\n", fm_bg_busy() ? "no" : "yes");
    fm_bg_add(0x4E, 200);
    fm_bg_quiet();
    printf("quiet empties it: %s\n", fm_bg_busy() ? "no" : "yes");
    {   /* the voices: started just after a frame, then sampled frame by
           frame (on the X16, the KERNAL's clock ticks after fmv_task) */
        uint32_t sum = 0;
        uint8_t f;
        wait(1);
        fmv_frame(0);
        for (f = 1; f <= FMV_FRAMES; f++) {
            wait(1);
            sum = sum * 31 + fmv_sample();
            fmv_frame(f);
        }
#if defined(FM_CHECKSUM)
        printf("voices: %04X%04X", sum2, sum1);
#else
        printf("voices:");
#endif
        printf(" levels %08lX\n", (unsigned long)sum);
        printf("all free after: %s\n", fmv_any() ? "no" : "yes");
    }
}

#endif
