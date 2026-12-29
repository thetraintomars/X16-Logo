/* test_sprite.c — sprite's host test: show.h on a PC (sprite.c's arrays),
   which must print what the X16 does (example/tests/show.expected;
   test.sh compares). Part of x16-kit (MIT licence; see ../README.md). */
#include "../example/show.h"

static uint8_t vram_byte(uint32_t a) { return sprite_host_vram[a]; }
static void wait_frame(void) { sprite_host_frame(); }

int main(void)
{
    show();
    return 0;
}
