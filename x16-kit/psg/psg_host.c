/* psg_host.c — psg on a PC, for tests: no sound, but the same checksum
   as the X16 over the bytes it writes to the PSG registers, and the
   queue played a tick at a time by psg_host_tick (the program calls it
   once a 60th as it waits: there is no interrupt). psg_host_trace logs
   every note. Part of x16-kit (MIT licence; see README.md). From X16
   Logo's host/hal_host.c. Not for the X16. */
#if !defined(__mos__)
#include <stdio.h>

#include "psg.h"

bool psg_host_trace;

static uint16_t snd_sum1, snd_sum2;
void snd_sum_byte(uint8_t b)
{
    snd_sum1 = (uint16_t)(snd_sum1 + b);
    snd_sum2 = (uint16_t)(snd_sum2 + snd_sum1);
}
uint32_t snd_checksum(void) { return ((uint32_t)snd_sum2 << 16) | snd_sum1; }
/* (the X16's reads its registers back; here the bytes it wrote are
   summed where they are written) */
void snd_sum_regs(uint8_t voice, uint8_t first, uint8_t n)
{
    (void)voice;
    (void)first;
    (void)n;
}

void snd_tone(uint8_t voice, uint16_t hz, uint8_t volume)
{
    uint16_t fw;
    if (voice >= SND_VOICES)
        return;
    if (psg_host_trace)
        printf("[snd voice=%u hz=%u vol=%u]\n", voice, hz, volume);
    fw = SND_FREQ_WORD(hz);
    snd_sum_byte(voice);
    snd_sum_byte((uint8_t)fw);
    snd_sum_byte((uint8_t)(fw >> 8));
    snd_sum_byte((uint8_t)(PSG_LR | (volume & 0x3F))); /* both speakers */
    snd_sum_byte(0x3F);                                /* square, 50% */
}

void snd_off(uint8_t voice)
{
    if (voice >= SND_VOICES)
        return;
    if (psg_host_trace)
        printf("[snd voice=%u off]\n", voice);
    snd_sum_byte(voice);
    snd_sum_byte(0);
}

void snd_all_off(void)
{
    uint8_t v;
    for (v = 0; v < SND_VOICES; ++v)
        snd_off(v);
}

/* the queue, as psg_task.S plays it each VSYNC; the task's register
   writes are not in the checksum on either platform */
#define BGQ_SIZE 16
static uint16_t bgq_hz[BGQ_SIZE], bgq_ticks[BGQ_SIZE];
static uint8_t bgq_head, bgq_tail;
static uint16_t bg_ticks;
static bool bg_busy;

bool snd_bg_add(uint16_t hz, uint16_t ticks)
{
    uint8_t next = (uint8_t)((bgq_tail + 1) % BGQ_SIZE);
    if (next == bgq_head)
        return false;
    bgq_hz[bgq_tail] = hz;
    bgq_ticks[bgq_tail] = ticks;
    bgq_tail = next;
    return true;
}

bool snd_bg_busy(void) { return bgq_head != bgq_tail || bg_busy; }

void psg_bg_quiet(void)
{
    bgq_head = bgq_tail;
    bg_ticks = 0;
    bg_busy = false;
    snd_off(SND_BG_VOICE);
}

void psg_host_tick(void)
{
    if (bg_ticks && --bg_ticks)
        return;
    if (bgq_head != bgq_tail) {
        if (psg_host_trace)
            printf("[bg hz=%u ticks=%u]\n", bgq_hz[bgq_head], bgq_ticks[bgq_head]);
        bg_ticks = bgq_ticks[bgq_head];
        bg_busy = true;
        bgq_head = (uint8_t)((bgq_head + 1) % BGQ_SIZE);
    } else if (bg_busy) {
        if (psg_host_trace)
            printf("[bg off]\n");
        bg_busy = false;
    }
}

void snd_task(void) {}
void snd_task_reset(void) {}
#endif
