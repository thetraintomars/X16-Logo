/* turtle_many.c — several turtles (turtle.h): where the turtles that
   aren't current keep their state, and swapping one in. TURTLE_MANY_BANK
   on the X16 if defined (turtle_place.h), the stored states in that bank
   too (not resident RAM: 32 turtles x 16 bytes); the same on a PC. Part
   of x16-kit (MIT licence; see README.md). From X16 Logo's
   services/turtles.c (its TELL and told list stay Logo's). */
#include "turtle_place.h"
#if defined(__mos__) && defined(TURTLE_MANY_BANK)
TURTLE_PLACE_IN(TURTLE_MANY_BANK)
#define MDATA TURTLE_DATA(TURTLE_MANY_BANK)
#else
#define MDATA
#endif

#include "gfx.h"
#include "turtle.h"
#include "turtle_sprite.h"

/* turtle n's state while it isn't current: slots[n - 1] */
static struct turtle_state slots[TURTLE_COUNT] MDATA;
uint8_t turtle_num = 1;

/* noinline, each: a program may reach them through FAR wrappers */
__attribute__((noinline)) void turtles_reset(void)
{
    for (uint8_t i = 1; i < TURTLE_COUNT; ++i) {
        struct turtle_state *t = &slots[i];
        t->x = t->y = t->h = 0;
        t->pen = true;
        t->shown = false;
        t->color = 1;
        t->shape = 0;
    }
    turtle_num = 1;
    /* every shape blank (transparent) */
    static const uint8_t blank[16];
    for (uint8_t s = 1; s <= SPR_SHAPES; ++s)
        for (uint8_t r = 0; r < 16; ++r)
            spr_shape_put_row(s, r, blank);
}

__attribute__((noinline)) void turtle_swap_in(uint8_t n)
{
    slots[turtle_num - 1] = turtle_cur;
    turtle_cur = slots[n - 1];
    turtle_num = n;
}

struct turtle_state *turtle_slot(uint8_t n) { return &slots[n - 1]; }

/* the image a shown turtle's sprite has at heading 0: its shape's, the
   triangle's, or the turtle's */
static uint8_t image0(const struct turtle_state *t)
{
    return t->shape == SPR_SHAPE_TRIANGLE ? SPR_IMG_TRIANGLE
           : t->shape                 ? (uint8_t)(SPR_IMG_SHAPE - 1 + t->shape)
                                      : 0;
}

__attribute__((noinline)) void turtles_home_all(void)
{
    TURTLE_ON_HOME_ALL(); /* the program's (Logo: its moving turtles stopped) */
    int16_t cx = (int16_t)(gfx_width() / 2), cy = (int16_t)(gfx_height() / 2);
    for (uint8_t n = 1; n <= TURTLE_COUNT; ++n) {
        struct turtle_state *t = n == turtle_num ? &turtle_cur : &slots[n - 1];
        t->x = t->y = t->h = 0;
        if (t->shown)
            spr_set(n, cx, cy, image0(t), true);
    }
}
