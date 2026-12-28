/* psg_config.h — X16 Forth's settings for x16-kit/psg (its psg_place.h
   says what each means): tones, the queue's C side and the voices in
   bank 7 with the PSG sound words (sys7.c), BGTONE on PSG voice 14 (voice
   15, as Logo's), the checksum in the test build (SOUND-CHECKSUM). The
   queue's task and data are resident (the defaults). Read by the
   assembler too: only #defines. */
#if defined(__mos__)
#define PSG_BANK 7
#define PSGV_BANK 7
#endif
#define SND_BG_VOICE 14
#if defined(FORTH_TEST_FILE)
#define PSG_CHECKSUM 1
#endif
