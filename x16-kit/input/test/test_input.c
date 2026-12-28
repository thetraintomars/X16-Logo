/* test_input.c — input's host test: look.h on a PC (input_host.c), its
   stand-in set as the X16's is with nobody at it, which must print what
   the X16 does (example/tests/look.expected); then the stand-in's own
   checks. Part of x16-kit (MIT licence; see ../README.md). */
#include "../example/look.h"

static void wait_frames(uint8_t n) { (void)n; }

int main(void)
{
    struct mouse_state m;
    uint16_t held;
    input_host_mouse(159, 119, 0); /* where the X16's pointer starts */
    /* no joysticks: the keyboard's (0) counts as connected only once a
       key has been used (the KERNAL's) */
    look();
    /* the stand-in: a press made, taken once; a joystick set */
    input_host_mouse(10, 20, 2);
    mouse_read(&m, true);
    if (m.click != 2 || m.x != 10 || m.cy != 20)
        printf("FAIL: the press\n");
    mouse_read(&m, true);
    if (m.click != 0 || m.buttons != 2)
        printf("FAIL: the press taken\n");
    input_host_joy(1, JOY_A | JOY_UP);
    if (!joy_read(1, &held) || held != (JOY_A | JOY_UP) || joy_read(2, &held))
        printf("FAIL: the joysticks\n");
    return 0;
}
