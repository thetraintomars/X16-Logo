/* look.h — what both input's host test (test/test_input.c) and its X16
   example (example/look.c) do, and print. Part of x16-kit (MIT licence;
   see ../README.md). On the X16 nobody is at the mouse or the keys: the
   pointer stays where it starts (the middle), with nothing pressed, and
   no joystick is connected (the keyboard's, 0, counts only once a key
   has been used); the host test sets its stand-in so. wait_frames(n) waits n 60ths. */
#ifndef INPUT_LOOK_H
#define INPUT_LOOK_H

#include <stdio.h>

#include "input.h"

static void wait_frames(uint8_t n);

static void look(void)
{
    struct mouse_state m;
    uint16_t held = 0;
    uint8_t n;
    printf("on before: %u\n", ms_on);
    mouse_on(40, 30); /* 320x240 */
    wait_frames(3);   /* the task samples it */
    mouse_read(&m, true);
    printf("mouse %d %d buttons %u click %u at %d %d, on %u\n", m.x, m.y, m.buttons, m.click,
           m.cx, m.cy, ms_on);
    mouse_on(80, 60); /* 640x480: the range only */
    wait_frames(3);
    mouse_read(&m, false);
    printf("still on: %u, presses %u\n", ms_on, ms_clicks);
    for (n = 0; n < 2; n++) {
        bool c = joy_read(n, &held);
        printf("joystick %u: %s, held %u\n", n, c ? "connected" : "none", c ? held : 0);
    }
    mouse_off();
    printf("off: %u\n", ms_on);
}

#endif
