/* turtles.c — several turtles (Step 8c): where the turtles that aren't
   current keep their state, and swapping one in. Code bank BANK_TURTLES
   (14); see turtle.h for the model.

   The stored states are x16-kit/turtle's (turtle_many.c), in this bank
   (src/turtle_config.h), not in resident RAM: 32 turtles x 16 bytes
   would cost resident room the C stack needs. So only code in this
   bank may touch them (turtle_slot). The current turtle's state is the
   kit's turtle_cur (resident), which the engine in bank 4 uses
   directly. */
#if defined(HAL_X16)
#pragma clang section text = ".bank14.text" rodata = ".bank14.rodata"
#define BANK14_DATA __attribute__((section(".bank14.data")))
#else
#define BANK14_DATA
#endif

#include "core/bank.h"
#include "services/turtle.h"
#include "services/motion.h"

/* the stored turtles, turtle_num and the swap are x16-kit/turtle's
   (turtle_many.c, in this bank: src/turtle_config.h); TELL's are here */
uint8_t told[TURTLES] = {1}, told_n = 1;
bool told_list;
uint8_t turtle_each_i;
static uint32_t ever_told = 1;   /* bit n-1: turtle n has been told */

/* At start-up, after turtle_init has set up turtle 1 (current): the
   others at home, heading 0, pen down in colour 1, hidden until first
   told (TELL shows them, as Atari Logo does). */
BANKED_ENTRY void turtles_init_impl(void)
{
    turtles_reset();   /* x16-kit/turtle: the others home and hidden, shapes blank */
    told[0] = 1;
    told_n = 1;
    told_list = false;
    ever_told = 1;
}

/* TELL: turtles n (told_n of them, 1..TURTLES) take the commands from
   now on. With show (TELL itself), one told for the first time appears,
   at home (Atari Logo's rule): it has never been current, so it is
   still there, in a slot. */
void turtles_tell(const uint8_t *n, uint8_t count, bool is_list, bool show)
{
    for (uint8_t i = 0; i < count; ++i) {
        uint32_t bit = (uint32_t)1 << (n[i] - 1);
        if (show && !(ever_told & bit)) {
            ever_told |= bit;
            turtle_slot(n[i])->shown = true;
            spr_set(n[i], (int16_t)(gfx_width() / 2), (int16_t)(gfx_height() / 2), 0, true);
        }
        told[i] = n[i];
    }
    told_n = count;
    told_list = is_list;
}

/* SETRES's every turtle home (turtles_home_all) and the swap
   (turtle_select, far.c) are x16-kit/turtle's (turtle_many.c) */
