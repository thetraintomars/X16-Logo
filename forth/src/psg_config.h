/* psg_config.h — X16 Forth's settings for x16-kit/psg (its psg_place.h
   says what each means): tones and the queue's C side in bank 8 with the
   sound words (sys8.c); the voices in bank 7 with fm's and song's drum
   kit (forth.h VOICE_BANK); BGTONE on PSG voice 14 (voice 15, as
   Logo's); the song's fade; the checksum in the test build
   (SOUND-CHECKSUM), whose register reads are bank 8's, reached from the
   voices through main.c's FAR stub. The queue's task and data are
   resident (the defaults). Read by the assembler too: only #defines
   (and C under !__ASSEMBLER__). */
#if defined(__mos__)
#define PSG_BANK 8
#define PSGV_BANK 7
#endif
#define SND_BG_VOICE 14
#define PSGV_FADE sg_fade
#if defined(FORTH_TEST_FILE)
#define PSG_CHECKSUM 1
#define PSGV_SUM_REGS b8_snd_sum_regs
#endif
#if !defined(__ASSEMBLER__) && defined(FORTH_TEST_FILE)
#include <stdint.h>
void b8_snd_sum_regs(uint8_t voice, uint8_t first, uint8_t n);
#endif
