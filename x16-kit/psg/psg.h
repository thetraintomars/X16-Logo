/* psg.h — VERA's PSG (programmable sound generator) for the Commander
   X16: tones, and a background queue of notes played by a 60 Hz task
   (x16-kit/vsync) while the program runs on. Part of x16-kit (MIT
   licence; see README.md). Settings: psg_place.h. On a PC (for tests),
   psg_host.c keeps the same checksum, and plays the queue and steps the
   voices a tick at a time. */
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

/* ---- voices (psg_voices.c, psg_vtask.S; from X16 Logo) ----
 * Notes that play in the background, each voice with its own wave,
 * volume, speakers and envelope, stepped once a frame (60 Hz) by
 * psgv_task. In PSGV_BANK if it is defined: call these from there.
 *
 * An envelope moves the voice's level (volume * 256, 0 .. 63 * 256):
 * up to peak at attack per tick, down to sustain at decay per tick,
 * held while the note lasts, then down to 0 at release per tick, when
 * the voice is free again. A rate of VOICE_NOW is a jump.
 *
 * voice_wave: wave (VOICE_PULSE, _SAW, _TRIANGLE, _NOISE) and pulse
 *   width (0-63, 63 an even square), for the next note and the one
 *   playing. voice_pan: VOICE_LEFT, VOICE_RIGHT or both (OR'ed).
 * voice_shape: the voice's envelope for its next notes: rising from 0
 *   to peak, then to sustain; the rates are levels per tick (at the
 *   start: peak and sustain 63, every rate VOICE_NOW).
 * voice_start: a note of PSG frequency word freq (SND_FREQ_WORD) for
 *   ticks 60ths then released (0: held until voice_release).
 * voice_release: let the note go (its release starts). voice_busy:
 *   true until the release has ended. voice_level: the level's top
 *   byte now, 0-63 (less PSGV_FADE for a psgv_ev_note note).
 * psgv_quiet: every voice silent and free now. psgv_any: true while
 *   any voice sounds, its release included.
 * A voice the program uses for snd_tone or the queue (SND_BG_VOICE) is
 * best kept out of these. */
#define VOICES SND_VOICES
#define VOICE_PULSE 0x00
#define VOICE_SAW 0x40
#define VOICE_TRIANGLE 0x80
#define VOICE_NOISE 0xC0
#define VOICE_LEFT 0x40
#define VOICE_RIGHT 0x80
#define VOICE_NOW 0x4000 /* a rate that covers 0..63 in one tick */
#define V_REWRITE 0x01   /* (internal) a volume register to write next frame */
void voice_wave(uint8_t v, uint8_t wave, uint8_t width);
void voice_pan(uint8_t v, uint8_t pan);
void voice_shape(uint8_t v, uint8_t peak, uint8_t sustain, uint16_t attack, uint16_t decay,
                 uint16_t release);
void voice_start(uint8_t v, uint16_t freq, uint16_t ticks);
void voice_release(uint8_t v);
bool voice_busy(uint8_t v);
uint8_t voice_level(uint8_t v);
void psgv_quiet(void);
bool psgv_any(void);
#if defined(PSGV_FADE_OWN)
extern volatile uint8_t psgv_fade;
#endif

/* From the program's own 60 Hz task (a sequencer's: Logo's songs), in
 * assembly, in PSGV_BANK, with VERA saved (vera_save):
 *   psgv_ev_note  X = voice: a note held until let go, of frequency word
 *                 psgv_ev_lo/hi, its envelope (voice_shape's) d =
 *                 psgv_ev_d quieter; PSGV_FADE quieter still
 *   psgv_ev_off   X = voice, A = d: let it go ($FF: cut, silent at once)
 * Both use A and X, and keep Y. */

/* the 60 Hz tasks (psg_task.S, psg_vtask.S), for the program's vs_tasks and
   vs_tasks_reset (x16-kit/vsync): one frame; and the queue made empty */
void snd_task(void);
void snd_task_reset(void);
/* psgv_task: one frame of the voices (in PSGV_BANK, mapped by vs_tasks;
   uses A and X, keeps Y) */
void psgv_task(void);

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
/* the voices: one frame of psgv_task; and psgv_ev_note, psgv_ev_off */
void psgv_host_tick(void);
void psgv_host_note(uint8_t v, uint16_t freq, uint8_t d);
void psgv_host_off(uint8_t v, uint8_t d);
#endif

#endif
