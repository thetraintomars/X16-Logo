/* test_fm.c — fm's host test: tune.h on a PC (fm_host.c), which must
   print what the X16 does (example/tests/tune.expected). Part of
   x16-kit (MIT licence; see ../README.md). */
#include "../example/tune.h"

static void wait(uint16_t ticks)
{
    while (ticks--) {
        fm_host_tick();
        fmv_host_tick();
    }
}

int main(void)
{
    tune();
    return 0;
}
