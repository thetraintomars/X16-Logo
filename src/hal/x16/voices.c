/* voices.c — what Logo adds on the X16 to x16-kit's voices (psg's
 * voice_*, fm's fmv_*; settings src/psg_config.h, src/fm_config.h), in
 * code bank 22 (BANK_VOICES) with them: the calls that cover the voices
 * and the song together (voices_busy, voices_quiet). The song's notes
 * and the drum kit are x16-kit/song's (src/song_config.h); voiceirq.s's
 * voice_task runs its and the voices' tasks.
 */
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#pragma clang section text = ".bank22.text" rodata = ".bank22.rodata"
#define VDATA __attribute__((section(".bank22.data.voices")))
#else
#define VDATA
#endif

#include "hal/hal.h"
#include "prims/song.h"
#include "sound.h"

/* noinline: reached through FAR (voices_busy_far, sound.c) */
__attribute__((noinline)) bool voices_busy(void)
{
    return sg_on || psgv_any() || fmv_any();
}

/* noinline: reached through FARV (voices_quiet_far, sound.c) */
__attribute__((noinline)) void voices_quiet(void)
{
    SEI();
    sg_on = 0;   /* no song (song.c), its notes not played */
    mb_n = 0;
    sg_fade = 0;
    CLI();
    fmv_quiet();
    psgv_quiet();
}
