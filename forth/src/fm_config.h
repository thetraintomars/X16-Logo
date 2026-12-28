/* fm_config.h — X16 Forth's settings for x16-kit/fm (its fm_place.h says
   what each means): PLAY's ROM bridge, the queue and BGPLAY's notation
   in bank 8 with the sound words (sys8.c); the voices in bank 7 with
   psg's and song's drum kit (forth.h VOICE_BANK), with song's hook for
   the kit's channels and the song's fade; BGPLAY on channel 6 (voice
   23, as Logo's; PLAY has 7, voice 24); the voices' notes in
   SOUND-CHECKSUM in the test build. The save area and PLAY's note
   string are resident (the defaults). Read by the assembler too: only
   #defines (and C under !__ASSEMBLER__). */
#if defined(__mos__)
#define FM_BANK 8
#define FMV_BANK 7
#endif
#define FM_BG_CHANNEL 6
#define FMV_FADE sg_fade
#define FMV_CLAIM(ch) song_kit_back(ch)
#if defined(FORTH_TEST_FILE)
#define FM_CHECKSUM 1
#endif
#if !defined(__ASSEMBLER__)
#include <stdint.h>
void song_kit_back(uint8_t ch);
#endif
