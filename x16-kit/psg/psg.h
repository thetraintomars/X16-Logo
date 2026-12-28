/* psg.h — VERA's PSG (programmable sound generator) for the Commander
   X16: tones, and a background queue of notes played by a 60 Hz task
   (x16-kit/vsync) while the program runs on. Part of x16-kit (MIT
   licence; see README.md). Settings: psg_place.h. On a PC (for tests),
   psg_host.c keeps the same checksum and plays the queue a tick at a
   time. */
#ifndef PSG_H
#define PSG_H

#include <stdbool.h>
#include <stdint.h>

#include "psg_place.h"

#define SND_VOICES 16
#define SND_MAX_HZ 24411 /* the largest that gives a 16-bit PSG frequency */
/* PSG frequency word = Hz * 2^17 / 48828.125 = Hz * 2.68435, taken as
   Hz * 2749 / 1024 (0.008% sharp) */
#define SND_FREQ_WORD(hz) ((uint16_t)(((uint32_t)(hz) * 2749u) >> 10))
#define PSG_LR 0xC0    /* both speakers */
#define PSG_PULSE 0x00 /* the pulse wave */

/* In PSG_BANK if it is defined: call these from there (or through a FAR
   wrapper). Voices are 0..SND_VOICES-1; volume 0-63. snd_tone plays a
   50% square wave on both speakers until snd_off. */
void snd_tone(uint8_t voice, uint16_t hz, uint8_t volume);
void snd_off(uint8_t voice);
void snd_all_off(void);

/* The background queue: notes played one after another on SND_BG_VOICE
   by the 60 Hz task, at SND_VOLUME. snd_bg_add queues hz (0: a rest)
   for ticks (>= 1) 60ths, false if the queue is full; it installs the
   dispatcher (vs_install) the first time. snd_bg_busy is true until the
   last note has ended. psg_bg_quiet empties the queue and silences the
   voice. */
bool snd_bg_add(uint16_t hz, uint16_t ticks);
bool snd_bg_busy(void);
void psg_bg_quiet(void);

/* the 60 Hz task (psg_task.S), for the program's vs_tasks and
   vs_tasks_reset (x16-kit/vsync): one frame; and the queue made empty */
void snd_task(void);
void snd_task_reset(void);

#if defined(PSG_CHECKSUM)
/* Fletcher-style: s1 the sum of the bytes, s2 the sum of s1, both mod
   2^16; s2 << 16 | s1. 0 if nothing was played. snd_sum_byte adds a
   byte (resident: a program's other sound code may add its own, as
   Logo's FM does); snd_sum_regs (X16, in PSG_BANK) adds voice and n of
   its registers from first, read back from VRAM. */
uint32_t snd_checksum(void);
void snd_sum_byte(uint8_t b);
void snd_sum_regs(uint8_t voice, uint8_t first, uint8_t n);
#else
static inline uint32_t snd_checksum(void) { return 0; }
#define snd_sum_byte(b) ((void)0)
#define snd_sum_regs(voice, first, n) ((void)0)
#endif

#if !defined(__mos__)
/* psg_host.c: one tick of the queue (the program calls it once a 60th
   as it waits); and a trace of every note on stdout when true */
void psg_host_tick(void);
extern bool psg_host_trace;
#endif

#endif
