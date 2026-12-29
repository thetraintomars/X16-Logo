/* con.c — X16 Logo's console helpers on both platforms: where output
   goes (con_redirected: a file, the editor, a count), and the 640x480
   module's check. Printing strings and numbers, MORE and Up/Down's
   history step are x16-kit/console's (console_text.c). */
#include "core/module.h"
#include "hal/hal.h"

int8_t con_output = -1;   /* see hal.h */
int8_t con_dribble = -1;  /* see hal.h */
uint32_t con_count;       /* see hal.h */

void ed_putc(char c);     /* services/edbuf.c */

bool con_redirected(char c)
{
    if (con_output == -1) {
        if (con_dribble >= 0)
            hal_fputc(con_dribble, c);
        return false;
    }
    if (con_output == CON_TO_COUNT)
        ++con_count;
    else
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no editor */
    if (con_output == CON_TO_EDITOR)
        ed_putc(c);
    else
#endif
        hal_fputc(con_output, c);   /* a failure: hal_fclose reports it */
    return true;
}

#if !defined(LOGO_SELFTEST)
/* x16-kit/gfx's GFX_MODE_ALLOWED (src/gfx_config.h), on both platforms:
   with the 640x480 module left out (core/module.h) the screen is always
   320x240: SETRES 640 gives its error, LORES only clears the drawing.
   Resident, as gfx_set_mode calls it. */
bool logo_gfx_allowed(uint8_t m)
{
    if (mod_out & MOD_HIRES) {
        if (m == GFX_HIRES)
            module_missing(MOD_HIRES);
        return false;
    }
    return true;
}
#endif
