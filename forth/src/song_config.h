/* song_config.h — X16 Forth's settings for x16-kit/song (its
   song_place.h says what each means): the player, its task and the
   patterns in bank 10 (forth.h SONG_PLAYER_BANK), the store the rest of
   that bank (forth.ld's __song_store), reached from the song words in
   bank 9 through main.c's FAR stubs; the drums' names in bank 9 with
   them; the drum kit and the mailbox's reader in bank 7 with the voices
   (VOICE_BANK). The state is resident (the default). Read by the
   assembler too: only #defines. */
#if defined(__mos__)
#define SONG_BANK 10
#define SONG_NAMES_BANK 9
#define SONG_KIT_BANK 7
#define SONG_STORE __song_store
#define SONG_STORE_SIZE ((uint16_t)(0xBFFC - (uintptr_t)__song_store))
#endif
