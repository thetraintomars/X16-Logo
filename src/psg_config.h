/* psg_config.h — X16 Logo's settings for x16-kit/psg (its psg_place.h
   says what each means): the C side in code bank 11 (BANK_SOUND) with
   the sound primitives, the task with the other bank 11 tasks, the queue
   in golden RAM (core/memmap.h: GOLDEN_SOUND), BGTONE on PSG voice 14
   (Logo's voice 15; TONE has 16), and the checksum in the test builds,
   which print it after a run so golden tests check sound on both. Read
   by assembly too: only #defines. */
#if defined(HAL_X16) && !defined(LOGO_SELFTEST)
#define PSG_BANK 11
#endif
#define PSG_TASK_SECTION .bank11.text.sndirq
#define PSG_QUEUE 0x0400
#define SND_BG_VOICE 14
#define SND_VOLUME 63
#if defined(LOGO_TEST_FILE) || defined(HAL_HOST)
#define PSG_CHECKSUM 1
#endif
