/* sound.h — shared by the X16 sound files: sound.c (resident), sndbank.c
   (code bank 11) and sndirq.s (the background queue's interrupt). */
#ifndef X16_SOUND_H
#define X16_SOUND_H

#include <stdbool.h>
#include <stdint.h>

#define PSG_PULSE 0x00
#define PSG_LR    0xC0   /* both speakers */

/* the queue, in golden RAM (sndirq.s): 16 entries */
#define BGQ_MASK 15
extern volatile uint8_t bgq_lo[16], bgq_hi[16], bgq_vol[16], bgq_tl[16], bgq_th[16];
extern volatile uint8_t bgq_head, bgq_tail, bg_busy;
extern volatile uint16_t bg_ticks;
extern bool snd_irq_on;          /* sndirq.s is installed */
void snd_irq_install(void);      /* code bank 11 */
void snd_irq_remove(void);       /* resident */

void snd_all_off(void);          /* code bank 11 */

/* the mouse, sampled by the same interrupt once mouse_start (sndbank.c)
   has turned it on (golden RAM, sndirq.s): position in pixels, buttons
   held (bit 0 left, 1 right, 2 middle), and the last press: which
   button (1 left, 2 right, 3 middle; BUTTON clears it) and where */
extern volatile uint8_t ms_on, ms_b, ms_click;
extern volatile uint16_t ms_x, ms_y, ms_cx, ms_cy;
void mouse_start_x16(void);      /* code bank 11 */
void mouse_start(void);          /* resident: FARV to it */

#if defined(LOGO_TEST_FILE)
extern uint16_t snd_sum1, snd_sum2;
void snd_sum_regs(uint8_t voice, uint8_t first, uint8_t n);   /* checksum */
#else
#define snd_sum_regs(voice, first, n) ((void)0)
#endif

#endif
