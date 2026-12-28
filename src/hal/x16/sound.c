/* sound.c — sound on the X16, the resident part: exit, and the ways
 * into banks 11 and 22. The PSG and its BGTONE queue are x16-kit/psg;
 * BGPLAY's queue and the mouse are sndbank.c and the 60 Hz tasks
 * (vstasks.s).
 */
#include "core/module.h"
#include <cx16.h>

#include "core/bank.h"
#include "hal/hal.h"
#include "sound.h"

#if defined(PSG_CHECKSUM)
/* x16-kit/psg's snd_sum_regs (bank 11) from bank 22 (its voices,
   psg_voices.c: PSGV_SUM_REGS in src/psg_config.h),
   which had no room for its own copy (2026-12-23); the checksum itself
   is the kit's (psg_res.c) */
FARV_STUB(snd_sum_regs_far, (uint8_t voice, uint8_t first, uint8_t n), (voice, first, n), BANK_SOUND, snd_sum_regs)
#endif

/* the dispatcher from code bank 22 (the kit's voices: PSGV_ON_START and
   FMV_ON_START in src/psg_config.h, src/fm_config.h), which can't call
   bank 11 */
__attribute__((noinline)) void vs_start(void)
{
    if (!vs_on)
        FARV(BANK_SOUND, vs_install());
}

/* QUIET and STOP (sndbank.c snd_quiet, bank 11): the voices too; none
   when the sound module is left out (core/module.h: its banks may be
   the heap's) */
__attribute__((noinline)) void voices_quiet_far(void)
{
    if (!(mod_out & MOD_SOUND))
        FARV(BANK_VOICES, voices_quiet());
}

/* SOUNDP (prims/sound.c, bank 11): NOTE's voices and songs (bank 22) */
__attribute__((noinline)) bool voices_busy_far(void)
{
    return !(mod_out & MOD_SOUND) && FAR(BANK_VOICES, voices_busy());
}


/* x16-kit/input's mouse_on in bank 11, from x16/input.c's mouse_get
   (bank 15) */
FARV_STUB(mouse_on_far, (uint8_t c, uint8_t r), (c, r), BANK_SOUND, mouse_on)

/* noinline: a FAR wrapper (bank.h rule 2), so it stays out of main */
__attribute__((noinline)) void snd_shutdown_x16(void)
{
    if (ms_on) {   /* hide the pointer, before the interrupt goes (as
                      x16-kit/input's mouse_off, which is in bank 15) */
        ms_on = 0;
        cx16_k_mouse_config(0, 0, 0);
    }
    vs_remove();   /* the dispatcher, if installed */
    FARV(BANK_SOUND, snd_all_off());
}
