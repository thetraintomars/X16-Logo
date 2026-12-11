/* mouse.c — the mouse for MOUSEPOS, BUTTONP, BUTTON, CLICKPOS (X16), in
 * code bank 13 with those primitives (src/prims/mouse.c). The KERNAL
 * moves its pointer (sprite 0) and our interrupt (sndirq.s mouse_tick)
 * copies the position, the buttons and the last press into golden RAM
 * 60 times a second; this reads them. HAL contract: hal.h mouse_get.
 */
#if !defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#pragma clang section text = ".bank13.text" rodata = ".bank13.rodata"
#endif

#include "hal/hal.h"
#include "sound.h"

void mouse_get(struct hal_mouse *m, bool take_click)
{
    if (!ms_on)
        mouse_start();   /* the first time: pointer on, sampling on */
    __asm__ volatile("sei");   /* a consistent copy: not mid-update */
    m->x = (int16_t)ms_x;
    m->y = (int16_t)ms_y;
    m->buttons = ms_b;
    m->click = ms_click;
    m->cx = (int16_t)ms_cx;
    m->cy = (int16_t)ms_cy;
    if (take_click)
        ms_click = 0;
    __asm__ volatile("cli");
}
