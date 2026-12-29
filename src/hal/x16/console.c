/* console.c — X16 Logo's side of its console. The console itself is
 * x16-kit/console (x16-kit/console/console.c: the text on VERA's layer
 * 1, TEXTSCREEN SPLITSCREEN FULLSCREEN, the line editor, MORE), with
 * Logo's settings and hooks in src/console_config.h. Here: the REPL's
 * flag for WHEN at the prompt, the STOP key, and the console following a
 * screen mode change.
 *
 * KERNAL screen mode $80 gives a 320x240 bitmap (layer 0) under a 40x30
 * text layer (layer 1); in 640x480 the text is 80x60. The turtle sprite
 * sits between the layers (z-depth 2), so opaque text covers it.
 */
#include <cbm.h>
#include <cx16.h>

#include "hal/hal.h"
#include "sound.h"   /* ms_on */

/* set by the REPL while it reads a line at the top level: only then may
   con_readline give up for WHEN's handlers (console_config.h) */
uint8_t con_wake;

bool kernal_stop(void);   /* stop.s */

bool hal_stop_key(void)
{
    if (con_more_stopped())   /* STOP at MORE's pause */
        return true;
    if (!kernal_stop())
        return false;
    while (cbm_k_getin())   /* drop the Ctrl+C and anything typed */
        ;
    return true;
}

#if !defined(LOGO_SELFTEST)
/* x16-kit/gfx's GFX_ON_MODE (src/gfx_config.h): after a mode change, in
   bank 25 with the kit's mode set-up, the console and the mouse's range
   (the text screen's cells) follow */
__attribute__((section(".bank25.text"), noinline)) void logo_gfx_mode(uint8_t m)
{
    con_resize(m == GFX_HIRES);
    if (ms_on)
        cx16_k_mouse_config(1, con_more_cols, (uint8_t)(con_more_rows + 1));
}
#endif
