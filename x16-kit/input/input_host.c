/* input_host.c — input on a PC, for tests: a mouse and joysticks that
   don't move but where the program puts them (input_host_mouse,
   input_host_joy). Part of x16-kit (MIT licence; see README.md). From X16
   Logo's host/hal_host.c. Not for the X16. */
#if !defined(__mos__)
#include "input.h"

volatile uint8_t ms_on, ms_clicks;
static struct mouse_state ms;
static uint16_t joy_held[5] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF}; /* none */

void input_host_mouse(int16_t x, int16_t y, uint8_t buttons)
{
    ms.x = ms.cx = x;
    ms.y = ms.cy = y;
    ms.buttons = (uint8_t)(buttons & 7);
    ms.click = ms.buttons & 1 ? 1 : ms.buttons & 2 ? 2 : ms.buttons & 4 ? 3 : 0;
    /* (not counted in ms_clicks: no press happened while running) */
}

void input_host_joy(uint8_t n, uint16_t held)
{
    if (n < 5)
        joy_held[n] = held;
}

void mouse_on(uint8_t cols, uint8_t rows)
{
    (void)cols;
    (void)rows;
    ms_on = 1;
}

void mouse_off(void) { ms_on = 0; }

void mouse_read(struct mouse_state *m, bool take_click)
{
    *m = ms;
    if (take_click)
        ms.click = 0;
}

bool joy_read(uint8_t n, uint16_t *held)
{
    if (n >= 5 || joy_held[n] == 0xFFFF)
        return false;
    *held = (uint16_t)(joy_held[n] & 0xFFF);
    return true;
}

void mouse_task(void) {}
void mouse_task_reset(void) {}
#endif
