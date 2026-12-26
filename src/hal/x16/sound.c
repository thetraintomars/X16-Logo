/* sound.c — VERA PSG (X16), the resident part: exit and the test
 * checksum. Everything else is only called from code bank 11 (the sound
 * primitives) or through FARV, so it lives there (sndbank.c); the
 * background queue is a task of the 60 Hz dispatcher (vsync.s,
 * sndirq.s).
 */
#include "core/module.h"
#include <cx16.h>

#include "core/bank.h"
#include "hal/hal.h"
#include "sound.h"

#if defined(LOGO_TEST_FILE)
#include "vera.h"
uint16_t snd_sum1, snd_sum2;
uint32_t snd_checksum(void) { return ((uint32_t)snd_sum2 << 16) | snd_sum1; }

/* Fletcher-style sum, as gfx_checksum: byte b */
void snd_sum_byte(uint8_t b)
{
    snd_sum1 += b;
    snd_sum2 += snd_sum1;
}

/* snd_sum_regs (sndbank.c, bank 11) from bank 22 (x16/voices.c), which
   had no room for its own copy (2026-12-23) */
__attribute__((noinline)) void snd_sum_regs_far(uint8_t voice, uint8_t first, uint8_t n)
{
    FARV(BANK_SOUND, snd_sum_regs(voice, first, n));
}
#else
uint32_t snd_checksum(void) { return 0; }
#endif

/* the dispatcher from code bank 22 (voices.c), which can't call bank 11 */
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

__attribute__((noinline)) void mouse_start(void)
{
    FARV(BANK_SOUND, mouse_start_x16());
}

/* noinline: a FAR wrapper (bank.h rule 2), so it stays out of main */
__attribute__((noinline)) void snd_shutdown_x16(void)
{
    if (ms_on) {   /* hide the pointer, before the interrupt goes */
        ms_on = 0;
        cx16_k_mouse_config(0, 0, 0);
    }
    vs_remove();   /* the dispatcher, if installed */
    FARV(BANK_SOUND, snd_all_off());
}
