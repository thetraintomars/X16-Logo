/* test_turtle.c — turtle's host test: drawings.h on a PC (x16-kit/gfx's
   gfx_host.c), whose output must be what the X16 prints
   (example/tests/walk.expected; test.sh compares). Part of x16-kit (MIT
   licence; see ../README.md). */
#include "../example/drawings.h"

uint16_t gfx_host_pal[256]; /* gfx_io.h: the program's palette (unused) */

int main(void)
{
    drawings();
    return 0;
}
