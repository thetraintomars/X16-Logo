/* sndbank.c — sound on the X16, the part in code bank 11 (BANK_SOUND):
 * the mouse's start, QUIET, and PLAY on its channel, called from the
 * sound primitives there (src/prims/sound.c) and, through FARV, from
 * err_stopped and snd_shutdown_x16. The PSG and BGTONE's queue are
 * x16-kit/psg, the FM and BGPLAY's queue x16-kit/fm (their configs put
 * them in this bank too). The rest is in sound.c.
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

__attribute__((noinline)) void snd_quiet(void)   /* FARV: err_stopped */
{
    fm_bg_quiet();    /* x16-kit/fm: BGPLAY's queue, and its note let go */
    psg_bg_quiet();   /* x16-kit/psg: BGTONE's queue, and its voice off */
#if !defined(LOGO_SELFTEST)
    voices_quiet_far();   /* NOTE's voices (bank 22) */
#endif
}

/* ---- PLAY on its channel (x16-kit/fm) --------------------------------- */

void fm_play(uint8_t len) { fm_play_text(FM_CHANNEL, len); }
void fm_patch_load(uint8_t patch) { fm_patch(FM_CHANNEL, patch); }
void fm_stop(void) { fm_release(FM_CHANNEL); }
