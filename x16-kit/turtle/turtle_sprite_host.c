/* turtle_sprite_host.c — the turtles' sprites on a PC, for tests:
   nothing shown, but each sprite as last set and the shapes' pixels
   kept (spr_host, spr_host_shapes), for the program's screenshots.
   Part of x16-kit (MIT licence; see README.md). From X16 Logo's
   host/hal_host.c. Not for the X16. */
#if !defined(__mos__)
#include <string.h>

#include "turtle_sprite.h"

struct spr_host_state spr_host[SPR_TURTLES + 1];
uint8_t spr_host_shapes[SPR_SHAPES][16][16];

void spr_init(void) {}
void spr_shutdown(void) {}
void spr_load_images(uint8_t bank) { (void)bank; }

void spr_shape_put_row(uint8_t s, uint8_t r, const uint8_t *px) { memcpy(spr_host_shapes[s - 1][r], px, 16); }
void spr_shape_get_row(uint8_t s, uint8_t r, uint8_t *px) { memcpy(px, spr_host_shapes[s - 1][r], 16); }

void spr_move(uint8_t n, int16_t x, int16_t y)
{
    if (n >= 1 && n <= SPR_TURTLES) {
        spr_host[n].x = x;
        spr_host[n].y = y;
    }
}

void spr_set(uint8_t n, int16_t x, int16_t y, uint8_t k, bool visible)
{
    if (n >= 1 && n <= SPR_TURTLES) {
        spr_host[n].visible = visible;
        spr_host[n].k = k;
        spr_host[n].x = x;
        spr_host[n].y = y;
    }
    SPR_NOTE(n, x, y, visible);
}
#endif
