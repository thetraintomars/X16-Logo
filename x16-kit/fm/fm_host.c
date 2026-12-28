/* fm_host.c — fm on a PC, for tests: nothing is played, but each call is
   logged when fm_host_trace is set, and the queue is played a tick at a
   time by fm_host_tick (the program calls it once a 60th as it waits);
   the voices are timed by fmv_host_tick as fmv_task.S does, and their
   instruments, volumes and notes logged (numbered after the PSG's 16
   voices, as X16 Logo numbers them: 17-24).
   Part of x16-kit (MIT licence; see README.md). From X16 Logo's
   host/hal_host.c. Not for the X16. */
#if !defined(__mos__)
#include <stdio.h>

#include "fm.h"

bool fm_host_trace;

static char fm_buf[FM_TEXT_MAX + 256];
char *fm_text(void) { return fm_buf; }

void fm_play_text(uint8_t channel, uint8_t len)
{
    (void)channel;
    if (fm_host_trace)
        printf("[fm play \"%.*s\"]\n", len, fm_buf);
}

void fm_patch(uint8_t channel, uint8_t patch)
{
    if (!fm_host_trace)
        return;
    if (channel == FM_BG_CHANNEL)
        printf("[fmbg patch %u]\n", patch);
    else
        printf("[fm patch %u]\n", patch);
}

void fm_release(uint8_t channel)
{
    (void)channel;
    if (fm_host_trace)
        printf("[fm release]\n");
}

/* the queue, as fm_task.S plays it each VSYNC */
static uint8_t fmq_kc[FM_BG_QUEUE];
static uint16_t fmq_ticks[FM_BG_QUEUE];
static uint8_t fmq_head, fmq_tail;
static uint16_t fm_ticks;
static bool fm_busy;

bool fm_bg_add(uint8_t kc, uint16_t ticks)
{
    uint8_t next = (uint8_t)((fmq_tail + 1) % FM_BG_QUEUE);
    if (next == fmq_head)
        return false;
    fmq_kc[fmq_tail] = kc;
    fmq_ticks[fmq_tail] = ticks;
    fmq_tail = next;
    return true;
}

bool fm_bg_busy(void) { return fmq_head != fmq_tail || fm_busy; }

void fm_bg_patch(uint8_t patch) { fm_patch(FM_BG_CHANNEL, patch); }

void fm_bg_quiet(void)
{
    fmq_head = fmq_tail;
    fm_ticks = 0;
    fm_busy = false;
}

void fm_host_tick(void)
{
    if (fm_ticks && --fm_ticks)
        return;
    if (fmq_head != fmq_tail) {
        if (fm_host_trace) {
            if (fmq_kc[fmq_head] == FM_REST)
                printf("[fmbg rest ticks=%u]\n", fmq_ticks[fmq_head]);
            else
                printf("[fmbg kc=%02X ticks=%u]\n", fmq_kc[fmq_head], fmq_ticks[fmq_head]);
        }
        fm_ticks = fmq_ticks[fmq_head];
        fm_busy = true;
        fmq_head = (uint8_t)((fmq_head + 1) % FM_BG_QUEUE);
    } else if (fm_busy) {
        if (fm_host_trace)
            printf("[fmbg off]\n");
        fm_busy = false;
    }
}

void fm_task(void) {}
void fm_task_reset(void) {}

/* ---- the voices, as fmv.c and fmv_task.S (state 0 free, 1 timed, 2
   held), with the checksum's bytes as the X16's test build reads them
   back ---- */
#if defined(FM_CHECKSUM)
void snd_sum_byte(uint8_t b); /* x16-kit/psg */
#else
#define snd_sum_byte(b) ((void)0)
#endif
#define FMV_NUM(ch) (17 + (ch)) /* in the trace */
extern volatile uint8_t FMV_FADE;
#if defined(FMV_FADE_OWN)
volatile uint8_t fmv_fade;
#endif
volatile uint8_t fv_state[FM_VOICES], fm_att[FM_VOICES], fm_cur[FM_VOICES], fm_na[FM_VOICES],
    fm_song[FM_VOICES];
static uint16_t fv_tk[FM_VOICES];
static uint8_t f_last;
uint8_t fmv_own[FM_PATCH_BYTES];
static void wob_put(uint8_t ch);

void fmv_host_set(uint8_t ch, uint8_t a)
{
    if (a != 0x7F && fm_song[ch]) {
        a = (uint8_t)(a + FMV_FADE);
        if (a > 0x7F)
            a = 0x7F;
    }
    fm_cur[ch] = a;
}

void fmv_instrument(uint8_t ch, uint8_t patch)
{
    FMV_CLAIM(ch);
    if (fm_host_trace)
        printf("[voice %u instrument %u]\n", FMV_NUM(ch), patch);
    fm_cur[ch] = fm_att[ch];
    wob_put(ch);
}

void fmv_own_load(uint8_t ch)
{
    FMV_CLAIM(ch);
    if (fm_host_trace) {
        printf("[voice %u instrument", FMV_NUM(ch));
        for (uint8_t k = 0; k < FM_PATCH_BYTES; ++k)
            printf(" %02X", fmv_own[k]);
        printf("]\n");
    }
    fm_cur[ch] = fm_att[ch];
    wob_put(ch);
}

void fmv_volume(uint8_t ch, uint8_t volume)
{
    FMV_CLAIM(ch);
    fm_att[ch] = fm_cur[ch] = volume ? (uint8_t)(63 - volume) : 0x7F;
    if (fm_host_trace)
        printf("[voice %u atten=%u]\n", FMV_NUM(ch), fm_att[ch]);
}

uint8_t fmv_level(uint8_t ch)
{
    return fv_state[ch] ? (uint8_t)(fm_cur[ch] >= 63 ? 0 : 63 - fm_cur[ch]) : 0;
}

void fmv_pan(uint8_t ch, uint8_t pan)
{
    FMV_CLAIM(ch);
    if (fm_host_trace)
        printf("[voice %u pan=%u]\n", FMV_NUM(ch), pan >> 6);
}

void fmv_start(uint8_t ch, uint8_t midi, uint8_t frac, uint16_t ticks)
{
    FMV_CLAIM(ch);
    if (fm_host_trace)
        printf("[voice %u fm note=%u frac=%u ticks=%u]\n", FMV_NUM(ch), midi, frac, ticks);
    fv_tk[ch] = ticks;
    fv_state[ch] = ticks ? 1 : 2;
    fm_cur[ch] = fm_att[ch]; /* as fmv.c puts it back */
    fm_song[ch] = 0;
    /* the YM2151's key code and fraction, as the X16's checksum reads
       them back: octave (C# to the next C) and note code */
    static const uint8_t code[12] = {0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14};
    snd_sum_byte((uint8_t)(16 + ch));
    snd_sum_byte((uint8_t)(((midi - 13) / 12) << 4 | code[(midi - 13) % 12]));
    snd_sum_byte((uint8_t)(frac << 2));
}

void fmv_release(uint8_t ch)
{
    if (fm_host_trace && fv_state[ch])
        printf("[voice %u fm off]\n", FMV_NUM(ch));
    fv_state[ch] = 0;
}

bool fmv_busy(uint8_t ch) { return fv_state[ch] != 0; }

bool fmv_any(void)
{
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
        if (fv_state[ch])
            return true;
    return false;
}

void fmv_quiet(void)
{
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
        fv_state[ch] = 0;
}

void fmv_read_levels(uint8_t ch) { (void)ch; }

void fmv_host_note(uint8_t ch, uint8_t kc, uint8_t kf, uint8_t d)
{
    /* as fmv_task.S: the voice's attenuation + d */
    fm_na[ch] = fm_att[ch] == 0x7F ? 0x7F : (uint8_t)(fm_att[ch] + d);
    fm_song[ch] = 1;
    fmv_host_set(ch, fm_na[ch]);
    if (fm_host_trace)
        printf("[voice %u fm kc=%02X kf=%02X atten=%u]\n", FMV_NUM(ch), kc, kf & 0xFC,
               fm_cur[ch]);
    fv_state[ch] = 2;
}

void fmv_host_off(uint8_t ch)
{
    if (fm_host_trace && fv_state[ch])
        printf("[voice %u fm off]\n", FMV_NUM(ch));
    fv_state[ch] = 0;
}

void fmv_host_tick(void)
{
    if (FMV_FADE != f_last) { /* the sequencer notes sounding: faded */
        f_last = FMV_FADE;
        for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
            if (fm_song[ch] && fv_state[ch])
                fmv_host_set(ch, fm_na[ch]);
    }
    for (int8_t ch = FM_VOICES - 1; ch >= 0; --ch)
        if (fv_state[ch] == 1 && --fv_tk[ch] == 0) {
            fv_state[ch] = 0;
            if (fm_host_trace)
                printf("[voice %u fm off]\n", FMV_NUM(ch));
        }
}
void fmv_task(void) {}

/* the LFO, as fmv_lfo.c: the registers it writes, summed as its test
   build reads them back */
static uint8_t wob[FM_VOICES];
static bool wob_on;

static void fm_sum_reg(uint8_t reg, uint8_t val)
{
    snd_sum_byte(reg);
    snd_sum_byte(val);
}

static void wob_put(uint8_t ch)
{
    if (fm_host_trace)
        printf("[voice %u vibrato=%u tremolo=%u]\n", FMV_NUM(ch), wob[ch] >> 4, wob[ch] & 3);
    fm_sum_reg((uint8_t)(0x38 + ch), wob[ch]);
}

static void wob_start(void)
{
    if (wob_on)
        return;
    wob_on = true;
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
        wob_put(ch);
}

void fmv_lfo(uint8_t op, uint8_t a, uint8_t b)
{
    static const uint8_t lfrq[53] = FM_WOBBLE_LFRQ;
    if (op == FMV_PUT) {
        wob_put(a);
        return;
    }
    wob_start();
    if (op == FMV_WOBBLE) {
        if (fm_host_trace)
            printf("[lfo lfrq=%u wave=%u]\n", lfrq[a], b);
        fm_sum_reg(0x18, lfrq[a]);
        fm_sum_reg(0x1B, b);
        return;
    }
    wob[a] = op == FMV_TREMOLO ? (uint8_t)((wob[a] & 0x70) | b) : (uint8_t)((wob[a] & 3) | b << 4);
    wob_put(a);
}
#endif
