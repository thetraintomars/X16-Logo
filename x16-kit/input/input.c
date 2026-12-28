/* input.c — the mouse's C side and the joysticks, on the X16:
   INPUT_BANK if defined (input_place.h). Part of x16-kit (MIT licence;
   see README.md). From X16 Logo's x16/input.c and x16/sndbank.c. The
   mouse's other side is input_task.S. */
#include "input_place.h"
#if defined(__mos__)
#if defined(INPUT_BANK)
INPUT_PLACE(INPUT_BANK)
#endif

#include <cx16.h>

#include "input.h"
#include "vsync.h"

#if defined(INPUT_ON_BANK)
#define ON_TEXT INPUT_TEXT(INPUT_ON_BANK)
#else
#define ON_TEXT
#endif
#define INPUT_SEI() __asm__ volatile("sei" ::: "memory")
#define INPUT_CLI() __asm__ volatile("cli" ::: "memory")

extern volatile uint16_t ms_x, ms_y, ms_cx, ms_cy; /* input_task.S */
extern volatile uint8_t ms_b, ms_click;

/* noinline: a program may reach it through a FAR wrapper (mouse_read
   and joy_read inline into their callers, usually one each) */
ON_TEXT __attribute__((noinline)) void mouse_on(uint8_t cols, uint8_t rows)
{
    cx16_k_mouse_config(1, cols, rows); /* the pointer, over this screen */
    if (ms_on)
        return;
    INPUT_ON_START(); /* the task samples it (the dispatcher, once) */
    mouse_pos_t p;
    uint8_t b = cx16_k_mouse_get(&p) & 7; /* a first sample, for the first look */
    INPUT_SEI();
    ms_x = ms_cx = (uint16_t)p.x;
    ms_y = ms_cy = (uint16_t)p.y;
    ms_b = b;
    ms_click = 0;
    ms_on = 1;
    INPUT_CLI();
}

ON_TEXT __attribute__((noinline)) void mouse_off(void)
{
    if (!ms_on)
        return;
    ms_on = 0;
    cx16_k_mouse_config(0, 0, 0);
}

void mouse_read(struct mouse_state *m, bool take_click)
{
    INPUT_SEI(); /* a consistent copy: not mid-update */
    m->x = (int16_t)ms_x;
    m->y = (int16_t)ms_y;
    m->buttons = ms_b;
    m->click = ms_click;
    m->cx = (int16_t)ms_cx;
    m->cy = (int16_t)ms_cy;
    if (take_click)
        ms_click = 0;
    INPUT_CLI();
}

/* the KERNAL reads the controllers every interrupt; JOYSTICK_GET gives
   the latest, active low (cx16.h JoyState: data0 B Y Select Start Up
   Down Left Right, data1 A X L R in its top four bits) */
bool joy_read(uint8_t n, uint16_t *held)
{
    JoyState j = cx16_k_joystick_get(n);
    if (j.detached)
        return false;
    *held = (uint16_t)((uint8_t)~j.data0 | (uint16_t)((uint8_t)~j.data1 >> 4) << 8);
    return true;
}
#endif
