/* fm_config.h — X16 Logo's settings for x16-kit/fm (its fm_place.h says
   what each means): in code bank 11 (BANK_SOUND) with the sound
   primitives, the task with the other bank 11 tasks, the registers saved
   around ROM calls and PLAY's note string in golden RAM (core/memmap.h),
   BGPLAY on channel 6 (Logo's voice 23). Read by assembly too: only
   #defines. */
#if defined(HAL_X16) && !defined(LOGO_SELFTEST)
#define FM_BANK 11
#define FM_TASK_SECTION .bank11.text.sndirq
#endif
#define FM_ZP_SAVE 0x0460
#define FM_TEXT 0x0500
#define FM_BG_CHANNEL 6
