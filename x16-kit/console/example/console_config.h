/* console_config.h — the example's settings for x16-kit/console: keys
   from a script (talk.h) and a history of two lines, so the PC and the
   X16 type alike. Part of x16-kit (MIT licence; see ../README.md). */
#include <stdbool.h>
#include <stdint.h>
int script_key(void);
int script_history(uint8_t back, char *buf, uint16_t max);
#define CON_GETIN() ((uint8_t)script_key())
#define CON_KEYP() false
#define CON_FRAME() ((void)0)
#define CON_HISTORY(back, buf, max) script_history((back), (buf), (max))
