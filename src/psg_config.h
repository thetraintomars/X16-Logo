/* psg_config.h — X16 Logo's settings for x16-kit/psg (its psg_place.h
   says what each means): the C side in code bank 11 (BANK_SOUND) with
   the sound primitives, the task with the other bank 11 tasks, the queue
   in golden RAM (core/memmap.h: GOLDEN_SOUND), BGTONE on PSG voice 14
   (Logo's voice 15; TONE has 16), and the checksum in the test builds,
   which print it after a run so golden tests check sound on both. Read
   by assembly too: only #defines (C declarations under
   !__ASSEMBLER__). */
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
/* the voices (NOTE ...): code bank 22 (BANK_VOICES) with their task,
   their state and the voice primitives (prims/voices.c); the song's
   FADE (prims/song.h) takes off their song notes' levels; the first
   note starts the dispatcher (x16/sound.c vs_start, resident); the
   checksum's register reads are in bank 11, reached through a FAR stub */
#if defined(HAL_X16) && !defined(LOGO_SELFTEST)
#define PSGV_BANK 22
#endif
#define PSGV_FADE sg_fade
#define PSGV_ON_START() vs_start()
#define PSGV_SUM_REGS snd_sum_regs_far
#if !defined(__ASSEMBLER__)
void vs_start(void);
#endif
