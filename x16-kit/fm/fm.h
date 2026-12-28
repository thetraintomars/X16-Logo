/* fm.h — the X16's YM2151 (FM) through the ROM's audio bank: play a note
   string in X16 BASIC's FMPLAY notation, load one of the ROM's
   instruments, let a note go; and a background queue of notes (key
   codes) played by a 60 Hz task (x16-kit/vsync) while the program runs
   on. Part of x16-kit (MIT licence; see README.md). Settings:
   fm_place.h. On a PC (for tests) fm_host.c logs what would be played
   and plays the queue a tick at a time. */
#ifndef FM_H
#define FM_H

#include <stdbool.h>
#include <stdint.h>

#include "fm_place.h"

#define FM_PATCHES 163 /* the ROM's instruments */
#define FM_REST 0xFF   /* a queued rest */

/* In FM_BANK if it is defined: call these from there (or through a FAR
   wrapper). Channels are 0-7.
   fm_text: the note string's buffer (FM_TEXT_MAX characters, with room
   for 256 more bytes past any length up to that).
   fm_play_text: play len characters of it on the channel; returns when
   they have played, or the STOP key was pressed.
   fm_patch: load ROM instrument 0..FM_PATCHES-1 onto the channel (with
   no wobble of its own: the LFO's settings are a program's).
   fm_release: let the channel's note go. */
char *fm_text(void);
void fm_play_text(uint8_t channel, uint8_t len);
void fm_patch(uint8_t channel, uint8_t patch);
void fm_release(uint8_t channel);

/* The queue: YM2151 key codes (octave in bits 6-4, note in 3-0, as
   register $28) played one after another on FM_BG_CHANNEL, each let go
   one tick before its end so repeated notes are heard. fm_bg_add queues
   kc (FM_REST: a rest) for ticks (>= 1) 60ths, false if it is full; it
   installs the dispatcher the first time. fm_bg_busy is true until the
   last note has ended. fm_bg_patch loads a ROM instrument onto the
   queue's channel. fm_bg_quiet empties the queue and lets its note go. */
bool fm_bg_add(uint8_t kc, uint16_t ticks);
bool fm_bg_busy(void);
void fm_bg_patch(uint8_t patch);
void fm_bg_quiet(void);

/* the 60 Hz task (fm_task.S), for the program's vs_tasks (with FM_BANK
   mapped) and vs_tasks_reset (x16-kit/vsync) */
void fm_task(void);
void fm_task_reset(void);

#if !defined(__mos__)
/* fm_host.c: one tick of the queue; a trace of each note when true */
void fm_host_tick(void);
extern bool fm_host_trace;
#endif

#endif
