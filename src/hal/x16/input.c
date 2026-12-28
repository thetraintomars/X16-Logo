/* input.c — the mouse and joysticks (X16), in code bank 15 (BANK_INPUT)
 * with their primitives (src/prims/input.c), over x16-kit/input
 * (src/input_config.h; its mouse_on is in bank 11, through sound.c's
 * mouse_on_far):
 * the KERNAL moves its pointer (sprite 0) and the kit's 60 Hz task
 * copies the position, the buttons and the last press into golden RAM
 * 60 times a second. HAL contract: hal.h mouse_get, joy_get.
 */
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#pragma clang section text = ".bank15.text" rodata = ".bank15.rodata"
#endif

#include "hal/hal.h"

#include "sound.h"

void mouse_get(struct mouse_state *m, bool take_click)
{
    if (!ms_on)   /* the first time: the pointer over the text screen's cells */
        mouse_on_far(con_more_cols, (uint8_t)(con_more_rows + 1));
    mouse_read(m, take_click);
}

bool joy_get(uint8_t n, uint16_t *held) { return joy_read(n, held); }
