/* tune.h — what both fm's host test (test/test_fm.c) and its X16 example
   (example/tune.c) do, and the lines both must print. Part of x16-kit
   (MIT licence; see ../README.md). wait(t) waits t 60ths: on the X16 by
   the KERNAL's clock, on a PC by ticking the queue. */
#ifndef FM_TUNE_H
#define FM_TUNE_H

#include <stdio.h>
#include <string.h>

#include "fm.h"

static void wait(uint16_t ticks);

static void tune(void)
{
    char *t = fm_text();
    fm_patch(0, 0); /* the ROM's piano */
    strcpy(t, "T240 O4 L16 C D E");
    fm_play_text(0, (uint8_t)strlen(t));
    printf("played\n");
    printf("idle before: %s\n", fm_bg_busy() ? "no" : "yes");
    fm_bg_patch(11);
    fm_bg_add(0x4E, 5); /* C, octave 4 */
    fm_bg_add(FM_REST, 5);
    fm_bg_add(0x52, 5); /* E */
    printf("busy after adding: %s\n", fm_bg_busy() ? "yes" : "no");
    wait(30);
    printf("done after 30 ticks: %s\n", fm_bg_busy() ? "no" : "yes");
    fm_bg_add(0x4E, 200);
    fm_bg_quiet();
    printf("quiet empties it: %s\n", fm_bg_busy() ? "no" : "yes");
}

#endif
