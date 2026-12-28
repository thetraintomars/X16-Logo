/* sound.h — shared by the X16 sound files: sound.c (resident), sndbank.c
   (code bank 11), and the 60 Hz tasks (vstasks.s). The PSG and FM themselves are x16-kit/psg and x16-kit/fm. */
#ifndef X16_SOUND_H
#define X16_SOUND_H

#include <stdbool.h>
#include <stdint.h>

/* the PSG, its BGTONE queue and the test checksum: x16-kit/psg
   (src/psg_config.h) */
#include "psg.h"
/* the 60 Hz dispatcher: x16-kit/vsync (vs_on, vs_install in bank 11 by
   src/vsync_config.h, vs_remove), installed by the first task's user;
   Logo's tasks are x16/vstasks.s */
#include "vsync.h"

void vs_start(void);             /* resident: vs_install from any bank */
void voices_quiet_far(void);     /* resident: voices_quiet (bank 22) */
bool voices_busy_far(void);      /* resident: voices_busy (bank 22) */

/* the mouse: x16-kit/input (src/input_config.h): ms_on, its task in
   bank 11 with the others (vstasks.s), and mouse_on (src/input_config.h)
   reached from bank 15 through mouse_on_far */
#include "input.h"
void mouse_on_far(uint8_t cols, uint8_t rows);   /* resident */

#if defined(PSG_CHECKSUM)
void snd_sum_regs_far(uint8_t voice, uint8_t first, uint8_t n);   /* resident */
#else
#define snd_sum_regs_far(voice, first, n) ((void)0)
#endif

#endif
