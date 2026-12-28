/* sndbank.c — sound on the X16, the part in code bank 11 (BANK_SOUND):
 * BGPLAY's queue, the mouse's start, QUIET, and PLAY through the ROM
 * (fm.s), called from the sound primitives there (src/prims/sound.c)
 * and, through FARV, from err_stopped and snd_shutdown_x16. The PSG
 * and BGTONE's queue are x16-kit/psg (src/psg_config.h puts its C side
 * in this bank too). The rest is in sound.c.
 */
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#pragma clang section text = ".bank11.text" rodata = ".bank11.rodata"
#endif

#include <cx16.h>

#include "core/memmap.h"
#include "hal/hal.h"
#include "sound.h"
#include "vera.h"

/* The mouse's start (the first mouse primitive; mouse.c through
   mouse_start in sound.c): the dispatcher in (it samples the mouse), the
   KERNAL's pointer shown for the screen (its size in 8-pixel text cells,
   40x30 or 80x60; it starts in the middle), and one sample now so the first look has
   one. noinline: reached through FARV (bank.h). */
__attribute__((noinline)) void mouse_start_x16(void)
{
    vs_install();   /* the dispatcher samples the mouse (once) */
    /* in the text screen's cells */
    cx16_k_mouse_config(1, con_more_cols, (uint8_t)(con_more_rows + 1));
    mouse_pos_t p;
    uint8_t b = cx16_k_mouse_get(&p) & 7;
    SEI();
    ms_x = ms_cx = (uint16_t)p.x;
    ms_y = ms_cy = (uint16_t)p.y;
    ms_b = b;
    ms_click = 0;
    ms_on = 1;
    CLI();
}

/* BGPLAY's queue (sndirq.s fm_task plays it): in this bank, which the
   interrupt has mapped while its tasks run. Same rules as the BGTONE
   queue: C writes an entry, then moves fmq_tail past it. */
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#define FMQ __attribute__((section(".bank11.data.fmq")))
#else
#define FMQ
#endif
FMQ volatile uint8_t fmq_kc[FM_BG_QUEUE] = {0}, fmq_tl[FM_BG_QUEUE] = {0},
    fmq_th[FM_BG_QUEUE] = {0};
FMQ volatile uint8_t fmq_head = 0, fmq_tail = 0, fm_busy = 0;
FMQ volatile uint16_t fm_ticks = 0;
void fm_keyoff(void);   /* sndirq.s: let go of FM_BG_CHANNEL's note */

bool fm_bg_add(uint8_t kc, uint16_t ticks)
{
    vs_install();
    uint8_t t = fmq_tail;
    uint8_t next = (uint8_t)((t + 1) & (FM_BG_QUEUE - 1));
    if (next == fmq_head)
        return false;
    fmq_kc[t] = kc;
    fmq_tl[t] = (uint8_t)ticks;
    fmq_th[t] = (uint8_t)(ticks >> 8);
    fmq_tail = next;
    return true;
}

bool fm_bg_busy(void) { return vs_on && (fmq_head != fmq_tail || fm_busy); }

__attribute__((noinline)) void snd_quiet(void)   /* FARV: err_stopped */
{
    SEI();
    fmq_head = fmq_tail;
    fm_ticks = 0;
    fm_busy = 0;
    fm_keyoff();
    CLI();
    psg_bg_quiet();   /* x16-kit/psg: BGTONE's queue, and its voice off */
#if !defined(LOGO_SELFTEST)
    voices_quiet_far();   /* NOTE's voices (bank 22) */
#endif
}

/* ---- FM (fm.s) ------------------------------------------------------- */

void fm_play_text(uint8_t channel, uint8_t len);
void fm_patch(uint8_t channel, uint8_t patch);
void fm_release(uint8_t channel);

char *fm_text(void) { return (char *)FM_TEXT; }
void fm_play(uint8_t len) { fm_play_text(FM_CHANNEL, len); }
void fm_patch_load(uint8_t patch) { fm_patch(FM_CHANNEL, patch); }
void fm_stop(void) { fm_release(FM_CHANNEL); }
void fm_bg_patch(uint8_t patch) { fm_patch(FM_BG_CHANNEL, patch); }
