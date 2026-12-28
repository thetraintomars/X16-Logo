/* fm_host.c — fm on a PC, for tests: nothing is played, but each call is
   logged when fm_host_trace is set, and the queue is played a tick at a
   time by fm_host_tick (the program calls it once a 60th as it waits).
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
#endif
