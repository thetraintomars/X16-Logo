/* sprite.c — the turtles' sprites at start-up and at the end (X16): the
 * sprites themselves are x16-kit/turtle's (turtle_sprite.c); SELFTEST.PRG
 * has an arrow of its own here. The bitmap drawing that was in this file
 * (gfx.c) is x16-kit/gfx.
 */
#include "hal/hal.h"
#include "vera.h"

/* ---- turtle sprite --------------------------------------------------- */

#if defined(LOGO_SELFTEST)
/* SELFTEST.PRG's turtle, as it has no TURTLES.BIN (LOGO.PRG loads the
   real images, spr_load_images, before any sprite is shown, so it
   doesn't keep this): a 16x16 arrow pointing up; '#' = body colour,
   '+' = outline, '.' = clear */
static const char turtle_img[16][17] = {
    ".......++.......",
    "......+##+......",
    "......+##+......",
    ".....+####+.....",
    ".....+####+.....",
    "....+######+....",
    "....+######+....",
    "...+########+...",
    "...+########+...",
    "..+##########+..",
    "..+##########+..",
    ".+############+.",
    ".+#####++#####+.",
    "+#####+..+#####+",
    "+####+....+####+",
    "+++++......+++++",
};
#endif

void spr_init_x16(void)
{
    spr_init();   /* x16-kit/turtle: every turtle hidden, sprites on */
#if defined(LOGO_SELFTEST)
    vera_addr0(VRAM_TURTLE, VERA_INC_1);
    for (uint8_t r = 0; r < 16; ++r)
        for (uint8_t c = 0; c < 16; ++c) {
            char p = turtle_img[r][c];
            VERA.data0 = p == '#' ? 5 /* green */ : p == '+' ? 1 /* white */ : 0;
        }
#endif
}

/* on the way out: hidden, sprites off (x16-kit/turtle) */
void spr_shutdown_x16(void) { spr_shutdown(); }
