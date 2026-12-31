/* dos_config.h — X16 Forth's settings for x16-kit/dos (its dos_place.h
   says what each means): in bank 17 (forth.h FILES_BANK) with the
   file-system words (dos17.c), which call it there. */
#if defined(__mos__)
#define DOS_BANK 17
#endif
#define DOS_CMD_MAX 243 /* names up to 248 characters (sys5.c FNAME_MAX), as the DOS's 255 allow */
