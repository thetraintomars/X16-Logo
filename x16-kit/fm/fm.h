/* fm.h — the X16's YM2151 (FM) through the ROM's audio bank: play a note
   string in X16 BASIC's FMPLAY notation, load one of the ROM's
   instruments, let a note go; and a background queue of notes (key
   codes) played by a 60 Hz task (x16-kit/vsync) while the program runs
   on; and eight voices with instruments of their own and the LFO. Part
   of x16-kit (MIT licence; see README.md). Settings: fm_place.h. On a
   PC (for tests) fm_host.c logs what would be played and plays the
   queue and times the voices a tick at a time. */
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
/* fm_bg_text (fm_bgtext.c, PC too): len characters of t, PLAY's
   notation in capitals, queued as notes. When the queue is full it
   calls room(), the program's (in the same bank), which waits a while
   and returns true to try again, or false to give up (the STOP key):
   then fm_bg_text returns false. Octave, length and tempo carry on from
   one call to the next. */
bool fm_bg_text(const char *t, uint16_t len, bool (*room)(void));
void fm_bg_patch(uint8_t patch);
void fm_bg_quiet(void);

/* ---- voices (fmv.c, fmv_lfo.c, fmv_rom.S, fmv_task.S; from X16 Logo)
 * Instrument voices on channels 0..FM_VOICES-1, in FMV_BANK if it is
 * defined (call these from there). Each plays its instrument (a ROM
 * patch, 0..FM_PATCHES-1, or one of the program's own), which has its
 * own envelope; fmv_task only times the note.
 * fmv_instrument: the instrument, for the next note. fmv_own_load: the
 * program's own instrument, fmv_own, in the ROM's patch format (26
 * bytes: $20 RL/FB/CON, $38 PMS/AMS, then the four operators' $40-$F8
 * registers in register order, M1 M2 C1 C2 each). fmv_volume: 0-63.
 * fmv_pan: VOICE_LEFT ($40), VOICE_RIGHT ($80) or both. fmv_start: MIDI
 * note midi (FM_MIDI_LO .. FM_MIDI_HI, 60 is middle C) plus frac 64ths
 * of a semitone (0-63), let go after ticks 60ths (0: held until
 * fmv_release). fmv_busy: true until the note is let go (its
 * instrument's release may sound on). fmv_level: the volume the note
 * sounding has (0-63; 0 when none). fmv_quiet: every note let go now;
 * fmv_any: true while any is held.
 * fmv_read_levels: channel ch's instrument levels (fm_base, fm_car)
 * read again from the ROM's copy of the chip, after the program has
 * loaded an instrument on it another way (fm_patch, PLAY); then
 * fmv_ev_note's notes there get their volumes right.
 * fmv_lfo: the YM2151's LFO, shared by every voice: FMV_WOBBLE its
 * speed a, in wobbles a second (0-52), and wave b (0 saw, 1 square, 2
 * triangle, 3 random); FMV_VIBRATO channel a's pitch wobble b (0-7);
 * FMV_TREMOLO its volume wobble b (0-3); FMV_PUT channel a's wobble put
 * back (after an instrument load: fmv_instrument does it). Only these
 * make the voices wobble, not an instrument's own settings. */
#define FM_VOICES 8
#define FM_MIDI_LO 13  /* C#0: the YM2151's lowest key code */
#define FM_MIDI_HI 108 /* C8 */
#define FM_PATCH_BYTES 26
extern uint8_t fmv_own[FM_PATCH_BYTES];
void fmv_instrument(uint8_t ch, uint8_t patch);
void fmv_own_load(uint8_t ch);
void fmv_volume(uint8_t ch, uint8_t volume);
void fmv_pan(uint8_t ch, uint8_t pan);
void fmv_start(uint8_t ch, uint8_t midi, uint8_t frac, uint16_t ticks);
void fmv_release(uint8_t ch);
bool fmv_busy(uint8_t ch);
uint8_t fmv_level(uint8_t ch);
void fmv_quiet(void);
bool fmv_any(void);
void fmv_read_levels(uint8_t ch);
enum { FMV_WOBBLE, FMV_VIBRATO, FMV_TREMOLO, FMV_PUT };
void fmv_lfo(uint8_t op, uint8_t a, uint8_t b);
/* the LFRQ register for each speed 0-52: the nearest of (16 + low 4
   bits) << top 4 bits, 52.9 Hz at 255 (MAME's ym2151), worked out
   once */
#define FM_WOBBLE_LFRQ                                                                         \
    {0,   163, 179, 188, 195, 199, 204, 208, 211, 213, 215, 218, 220, 222,                     \
     224, 226, 227, 228, 229, 230, 231, 233, 234, 235, 236, 237, 238, 240,                     \
     240, 241, 242, 242, 243, 243, 244, 245, 245, 246, 246, 247, 247, 248,                     \
     249, 249, 250, 250, 251, 252, 252, 253, 253, 254, 254}
#if defined(FMV_FADE_OWN)
extern volatile uint8_t fmv_fade;
#endif

/* Each voice's state, for a program's own task that borrows channels
 * (Logo's drum kit): fv_state 0 free, 1 timed, 2 held; fm_att the
 * attenuation fmv_volume gave (0 loud .. $7F silent); fm_cur the
 * carriers' now; fm_na a fmv_ev_note note's own; fm_song $80 while the
 * note is fmv_ev_note's (FMV_FADE makes it quieter); fm_base the four
 * operators' TL levels as the instrument has them (M1 M2 C1 C2), fm_car
 * which of them are carriers (bit k). */
extern volatile uint8_t fv_state[FM_VOICES], fm_att[FM_VOICES], fm_cur[FM_VOICES],
    fm_na[FM_VOICES], fm_song[FM_VOICES];
#if defined(__mos__)
extern volatile uint8_t fm_base[FM_VOICES * 4], fm_car[FM_VOICES];
/* the ROM's copy of a register (the chip can't be read back), and a
   register written through the ROM (which keeps its copy, and adds its
   attenuation to a carrier's TL); in FMV_BANK */
uint8_t fv_rom_read(uint8_t reg);
void fv_rom_write(uint8_t value, uint8_t reg);
/* the ROM's drum (25-87) onto channel ch: its patch, key code and
   fraction; not played */
void fv_rom_drum(uint8_t ch, uint8_t drum);
/* fv_put: register reg = data, straight to the chip (not the ROM's
   copy), once it isn't busy; from C with interrupts off, or the task */
void fv_put(uint8_t data, uint8_t reg);
#endif

/* From the program's own 60 Hz task (a sequencer's: Logo's songs), in
 * assembly, in FMV_BANK:
 *   fmv_ev_note  X = channel: a note held until let go, key code
 *                fmv_ev_kc and fraction register fmv_ev_kf, fmv_ev_d
 *                more attenuation than the voice's volume, and
 *                FMV_FADE more still
 *   fmv_ev_off   X = channel: let it go
 *   fmv_set      X = channel, A = attenuation: the note's, with the
 *                fade if fm_song, written to the carriers
 *   fv_put       A = data, X = register
 * Each uses A and X, and keeps Y. */

/* the 60 Hz tasks (fm_task.S, fmv_task.S), for the program's vs_tasks
   (with FM_BANK, or FMV_BANK, mapped) and vs_tasks_reset (x16-kit/vsync) */
void fm_task(void);
void fm_task_reset(void);
void fmv_task(void);

#if !defined(__mos__)
/* fm_host.c: one tick of the queue; a trace of each note when true */
void fm_host_tick(void);
extern bool fm_host_trace;
/* the voices: one frame of fmv_task; fmv_ev_note, fmv_ev_off, fmv_set */
void fmv_host_tick(void);
void fmv_host_note(uint8_t ch, uint8_t kc, uint8_t kf, uint8_t d);
void fmv_host_off(uint8_t ch);
void fmv_host_set(uint8_t ch, uint8_t a);
#endif

#endif
