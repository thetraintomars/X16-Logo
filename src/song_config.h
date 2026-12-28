/* song_config.h — X16 Logo's settings for x16-kit/song (its song_place.h
   says what each means): the player, its task and the patterns in code
   bank 23 (BANK_SONG) with Logo's PATTERN and the rest (prims/song.c),
   the store the rest of that bank (logo.ld's __song_store); the drum
   kit and the mailbox's reader in bank 22 with the voices; the state in
   golden RAM at $04A0 (core/memmap.h), as before; WHEN [beat]'s flag;
   the first song starts the dispatcher (x16/sound.c vs_start); core/
   divide.c's udiv16. SELFTEST.PRG has no code banks. Read by the
   assembler too: only #defines (C declarations under !__ASSEMBLER__). */
#if defined(HAL_X16) && !defined(LOGO_SELFTEST)
#define SONG_BANK 23
#define SONG_KIT_BANK 22
#define SONG_NAMES_BANK 24   /* with prims/drums.c, the names' Logo side */
#endif
#if defined(HAL_X16)
#define SONG_STATE 0x04A0
#define SONG_STORE __song_store
#define SONG_STORE_SIZE ((uint16_t)(0xBFFC - (uintptr_t)__song_store))
#define SONG_ON_START() vs_start()
#define SONG_UDIV16 udiv16
#else
#define SONG_STORE_SIZE 6144
#endif
#define SONG_BEAT_FLAG ev_any
#if !defined(__ASSEMBLER__) && defined(HAL_X16)
#include <stdint.h>
void vs_start(void);
uint16_t udiv16(uint16_t n, uint16_t d);
#endif
