/* dos_config.h — X16 Logo's settings for x16-kit/dos (its dos_place.h
   says what each means): in bank 18 (core/bank.h BANK_DIR) with the
   rest of hal/x16/dir.c, which reaches it through resident wrappers;
   the self-test has no code banks. */
#if defined(HAL_X16) && !defined(LOGO_SELFTEST)
#define DOS_BANK 18
#endif
#define DOS_CMD_MAX 243  /* hal.h HAL_NAME_MAX (248), as far as "CD:" and "$:...=D" let it */
/* the command in hal/x16/file.h's DOS_NAME (the REPL line's top half),
   not on the C stack */
extern char repl_line[];
#define DOS_CMD_BUF (repl_line + 256)
