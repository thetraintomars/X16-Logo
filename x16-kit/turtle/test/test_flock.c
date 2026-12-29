/* test_flock.c — turtle's sprites host test: flock.h on a PC, the
   sprites as turtle_sprite_host.c keeps them, which must print what the
   X16 does (example/tests/flock.expected; test.sh compares). Part of
   x16-kit (MIT licence; see ../README.md). */
#include "../example/flock.h"

uint16_t gfx_host_pal[256]; /* gfx_io.h: the program's palette (unused) */

static void sprite_seen(uint8_t n, bool *shown, int16_t *x, int16_t *y, uint8_t *k)
{
    *shown = spr_host[n].visible;
    *x = spr_host[n].x;
    *y = spr_host[n].y;
    *k = spr_host[n].k;
}

int main(void)
{
    spr_init();
    flock();
    return 0;
}
