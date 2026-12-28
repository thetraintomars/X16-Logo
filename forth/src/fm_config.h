/* fm_config.h — X16 Forth's settings for x16-kit/fm (its fm_place.h says
   what each means): all of it in bank 8 with the FM words (sys8.c),
   BGPLAY on channel 6 (voice 23, as Logo's; PLAY has 7, voice 24), the
   voices' notes in SOUND-CHECKSUM in the test build. The save area and
   PLAY's note string are resident (the defaults). Read by the assembler
   too: only #defines. */
#if defined(__mos__)
#define FM_BANK 8
#define FMV_BANK 8
#endif
#define FM_BG_CHANNEL 6
#if defined(FORTH_TEST_FILE)
#define FM_CHECKSUM 1
#endif
