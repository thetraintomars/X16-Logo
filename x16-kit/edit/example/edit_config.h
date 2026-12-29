/* edit_config.h — the example's settings for x16-kit/edit: keys from a
   script (write.h), so the PC and the X16 edit alike; the text in the
   default banks (the top of 512 KB), the map at the default $14400.
   Part of x16-kit (MIT licence; see ../README.md). */
int script_key(void);
#define EDIT_GETKEY() script_key()
#define EDIT_GETKEY_WAIT(t) ((void)(t), script_key())
#define EDIT_KEYP() 0
#define EDIT_WAIT(t) ((void)(t))
