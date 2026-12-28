/* sndbank.c — sound on the X16, the part in code bank 11 (BANK_SOUND):
 * QUIET, and PLAY on its channel, called from the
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
