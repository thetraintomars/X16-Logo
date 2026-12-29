/* dos_config.h — X16 Logo's settings for x16-kit/dos (its dos_place.h
   says what each means): in bank 18 (core/bank.h BANK_DIR) with the
   rest of hal/x16/dir.c, which reaches it through resident wrappers;
   the self-test has no code banks. */
#if defined(HAL_X16) && !defined(LOGO_SELFTEST)
#define DOS_BANK 18
#endif
#define DOS_CMD_MAX 40   /* hal.h HAL_NAME_MAX */
