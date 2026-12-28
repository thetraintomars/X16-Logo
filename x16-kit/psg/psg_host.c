/* psg_host.c — psg on a PC, for tests: no sound, but the same checksum
   as the X16 over the bytes it writes to the PSG registers, and the
   queue played a tick at a time by psg_host_tick (the program calls it
   once a 60th as it waits: there is no interrupt), and the voices
   stepped by psgv_host_tick with psgv_task's arithmetic, so their
   levels agree. psg_host_trace logs every note. Part of x16-kit (MIT licence; see README.md). From X16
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

/* ---- the voices, as psg_voices.c and psg_vtask.S; the checksum has
   the writes the X16's C side makes, not the task's ---- */
extern volatile uint8_t PSGV_FADE;
#if defined(PSGV_FADE_OWN)
volatile uint8_t psgv_fade;
#endif
#define V16(x) {x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x}
static uint8_t v_phase[VOICES], v_peak[VOICES], v_sus[VOICES], v_last[VOICES], v_song[VOICES];
static uint8_t v_pan[VOICES] = V16(PSG_LR), v_wave[VOICES] = V16(0x3F);
static uint16_t v_lvl[VOICES], v_ar[VOICES], v_dr[VOICES], v_rr[VOICES], v_tk[VOICES];
/* voice_shape's envelopes (psg_voices.c's t_*) */
static uint8_t t_peak[VOICES] = V16(63), t_sus[VOICES] = V16(63);
static uint16_t t_ar[VOICES] = V16(VOICE_NOW), t_dr[VOICES] = V16(VOICE_NOW),
                t_rr[VOICES] = V16(VOICE_NOW);

static void put_wave(uint8_t v)
{
    snd_sum_byte(v);
    snd_sum_byte(v_wave[v]);
    if (psg_host_trace)
        printf("[voice %u wave=%02X]\n", v + 1, v_wave[v]);
}

void voice_wave(uint8_t v, uint8_t wave, uint8_t width)
{
    v_wave[v] = (uint8_t)(wave | (width & 0x3F));
    put_wave(v);
}

void voice_pan(uint8_t v, uint8_t pan)
{
    v_pan[v] = pan;
    v_last[v] = V_REWRITE;
}

void voice_shape(uint8_t v, uint8_t peak, uint8_t sustain, uint16_t attack, uint16_t decay,
                 uint16_t release)
{
    t_peak[v] = peak;
    t_sus[v] = sustain;
    t_ar[v] = attack;
    t_dr[v] = decay;
    t_rr[v] = release;
}

/* a note from voice v's envelope (voice_start's, and psgv_ev_note's), d
   quieter */
static void v_go(uint8_t v, uint16_t freq, uint16_t ticks, uint8_t d)
{
    v_peak[v] = t_peak[v] > d ? (uint8_t)(t_peak[v] - d) : 0;
    v_sus[v] = t_sus[v] > d ? (uint8_t)(t_sus[v] - d) : 0;
    if (psg_host_trace)
        printf("[voice %u note freq=%u ticks=%u peak=%u sus=%u rates=%u,%u,%u]\n", v + 1, freq,
               ticks, v_peak[v], v_sus[v], t_ar[v], t_dr[v], t_rr[v]);
    v_ar[v] = t_ar[v];
    v_dr[v] = t_dr[v];
    v_rr[v] = t_rr[v];
    v_tk[v] = ticks;
    v_lvl[v] = 0;
    v_last[v] = V_REWRITE;
    v_phase[v] = 1;
}

void voice_start(uint8_t v, uint16_t freq, uint16_t ticks)
{
    v_go(v, freq, ticks, 0);
    v_song[v] = 0;
    snd_sum_byte(v);
    snd_sum_byte((uint8_t)freq);
    snd_sum_byte((uint8_t)(freq >> 8));
    put_wave(v);
}

void voice_release(uint8_t v)
{
    if (v_phase[v] && v_phase[v] < 4) {
        v_tk[v] = 0;
        v_phase[v] = 4;
    }
}

bool voice_busy(uint8_t v) { return v_phase[v] != 0; }

uint8_t voice_level(uint8_t v)
{
    uint8_t l = v_phase[v] ? (uint8_t)(v_lvl[v] >> 8) : 0;
    if (v_song[v])
        l = l > PSGV_FADE ? (uint8_t)(l - PSGV_FADE) : 0;
    return l;
}

bool psgv_any(void)
{
    for (uint8_t v = 0; v < VOICES; ++v)
        if (v_phase[v])
            return true;
    return false;
}

void psgv_quiet(void)
{
    for (uint8_t v = 0; v < VOICES; ++v) {
        v_phase[v] = 0;
        v_lvl[v] = 0;
        v_tk[v] = 0;
        v_last[v] = 0;
    }
}

void psgv_host_note(uint8_t v, uint16_t freq, uint8_t d)
{
    v_go(v, freq, 0, d);
    v_song[v] = 1;
}

void psgv_host_off(uint8_t v, uint8_t d)
{
    if (d == 0xFF) { /* cut */
        v_phase[v] = 0;
        v_lvl[v] = 0;
    } else {
        voice_release(v);
    }
}

void psgv_host_tick(void)
{
    for (int8_t v = VOICES - 1; v >= 0; --v) {
        uint8_t out;
        if (!v_phase[v]) {
            if (!v_last[v])
                continue;
            out = 0;
        } else {
            if (v_tk[v] && --v_tk[v] == 0)
                v_phase[v] = 4;
            uint32_t l = v_lvl[v];
            switch (v_phase[v]) {
            case 1:
                l += v_ar[v];
                if ((l >> 8) >= v_peak[v]) {
                    l = (uint32_t)v_peak[v] << 8;
                    v_phase[v] = 2;
                }
                break;
            case 2:
                if (l < v_dr[v] || ((l - v_dr[v]) >> 8) < v_sus[v]) {
                    l = (uint32_t)v_sus[v] << 8;
                    v_phase[v] = 3;
                } else {
                    l -= v_dr[v];
                }
                break;
            case 4:
                if (l <= v_rr[v]) {
                    l = 0;
                    v_phase[v] = 0;
                } else {
                    l -= v_rr[v];
                }
                break;
            }
            v_lvl[v] = (uint16_t)l;
            uint8_t lv = (uint8_t)(l >> 8);
            if (v_song[v]) /* less the fade */
                lv = lv > PSGV_FADE ? (uint8_t)(lv - PSGV_FADE) : 0;
            out = v_phase[v] ? (uint8_t)(v_pan[v] | lv) : 0;
        }
        if (out != v_last[v]) {
            v_last[v] = out;
            if (psg_host_trace)
                printf("[voice %u vol=%u]\n", v + 1, out & 0x3F);
        }
    }
}
void psgv_task(void) {}
#endif
