/* sound.h — shared by the X16 sound files: sound.c (resident), sndbank.c
   (code bank 11), and the 60 Hz tasks (vstasks.s) with mouseirq.s (the
   mouse). The PSG and FM themselves are x16-kit/psg and x16-kit/fm. */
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

/* the mouse, sampled by the dispatcher's mouse task once mouse_start
   (sndbank.c) has turned it on (golden RAM, mouseirq.s): position in pixels, buttons
   held (bit 0 left, 1 right, 2 middle), and the last press: which
   button (1 left, 2 right, 3 middle; BUTTON clears it) and where */
extern volatile uint8_t ms_on, ms_b, ms_click;
extern volatile uint16_t ms_x, ms_y, ms_cx, ms_cy;
void mouse_start_x16(void);      /* code bank 11 */
void mouse_start(void);          /* resident: FARV to it */

#if defined(PSG_CHECKSUM)
void snd_sum_regs_far(uint8_t voice, uint8_t first, uint8_t n);   /* resident */
#else
#define snd_sum_regs_far(voice, first, n) ((void)0)
#endif

#endif
