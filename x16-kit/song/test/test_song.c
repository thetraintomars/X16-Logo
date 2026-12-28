/* test_song.c — song's host test: tunes.h on a PC (song_host.c, with
   psg's and fm's host voices), which must print what the X16 does
   (example/tests/play.expected, test.sh compares). Part of x16-kit (MIT
   licence; see ../README.md). */
#include "../example/tunes.h"

static void wait_frame(void)
{
    song_host_tick();
    fmv_host_tick();
    psgv_host_tick();
}

int main(void)
{
    tunes();
    return 0;
}
