/* fm_config.h — X16 Logo's settings for x16-kit/fm (its fm_place.h says
   what each means): in code bank 11 (BANK_SOUND) with the sound
   primitives, the task with the other bank 11 tasks, the registers saved
   around ROM calls and PLAY's note string in golden RAM (core/memmap.h),
   BGPLAY on channel 6 (Logo's voice 23). Read by assembly too: only
   #defines, and C declarations under !__ASSEMBLER__. */
#if defined(HAL_X16) && !defined(LOGO_SELFTEST)
#define FM_BANK 11
#define FM_TASK_SECTION .bank11.text.sndirq
#endif
#define FM_ZP_SAVE 0x0460
#define FM_TEXT 0x0500
#define FM_BG_CHANNEL 6
/* core/divide.c's, for BGPLAY's notation (x16-kit/fm fm_bgtext.c) */
#if defined(HAL_X16)
#define FM_UDIV16 udiv16
#if !defined(__ASSEMBLER__)
#include <stdint.h>
uint16_t udiv16(uint16_t n, uint16_t d);
#endif
#endif
/* the voices (Logo's 17-24, NOTE ... and INSTRUMENT ...): code bank 22
   with the PSG voices (src/psg_config.h), the song's FADE, the drum
   kit's hook (x16-kit/song's song_kit_back: a channel the kit borrowed
   gets its instrument back before Logo uses it), and the checksum in
   the test builds. SELFTEST.PRG leaves the LFO out. */
#if defined(HAL_X16) && !defined(LOGO_SELFTEST)
#define FMV_BANK 22
#endif
#if defined(LOGO_SELFTEST)
#define FMV_NO_LFO 1
#endif
#define FMV_FADE sg_fade
#define FMV_ON_START() vs_start()
#define FMV_CLAIM(ch) song_kit_back(ch)
#if defined(LOGO_TEST_FILE) || defined(HAL_HOST)
#define FM_CHECKSUM 1
#endif
#if !defined(__ASSEMBLER__)
#include <stdint.h>
void vs_start(void);
void song_kit_back(uint8_t ch);
#endif
