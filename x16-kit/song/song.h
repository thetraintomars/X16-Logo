/* song.h — songs for the Commander X16: patterns of steps played in the
   background by a 60 Hz task (x16-kit/vsync) on x16-kit/psg's and
   x16-kit/fm's voices, with a drum kit (the ROM's FM drums, or any
   voice). Part of x16-kit (MIT licence; see README.md). From X16 Logo's
   songs (PATTERN, PLAYSONG ...), whose notation stays Logo's: a program
   builds its patterns with song_begin, song_voice, song_step and
   song_end. Settings: song_place.h. On a PC, song_host.c plays them a
   tick at a time with the same steps. */
#ifndef SONG_H
#define SONG_H

#include <stdbool.h>
#include <stdint.h>

#include "song_place.h"

#define SONG_PATTERNS 16 /* patterns stored at once */
#define SONG_NAME 15     /* characters in a name */
#define SONG_TRACKS 8    /* tracks in a pattern */
#define SONG_LIST 32     /* patterns in a song */
#define SONG_NONE 0xFF
#define SONG_KIT_V 24 /* a kit track's voice: its steps are drums */
#define SONG_MB 16    /* notes in the mailbox a frame */

/* ---- the state both banks and the program read (SONG_STATE) ----
   sg_on: 1 while a song plays; sg_beats: its beats so far; mb_n bytes
   of notes in mb, 4 each (the voice 0-24, +$80: let go; its pitch, two
   bytes: PSG the frequency word, FM the key code then the key fraction
   register + 1, the kit the drum then 1; then d, how much quieter than
   the voice's volume, 63 - the step's volume, 0 none, $FF with a let go:
   cut, silent at once); sg_fade: how much quieter the song's notes are
   now, 0-63 (the voices' PSGV_FADE and FMV_FADE);
   kit_pool: bit c, FM channel c (0-5) is the kit's to load drums onto;
   kit_need: bit g - 25, drum g is in a stored pattern */
extern volatile uint8_t sg_on, sg_beats, mb_n, mb[SONG_MB * 4], sg_fade, kit_pool, kit_need[8];

/* ---- patterns (song.c, in SONG_BANK) ----
   A pattern is up to SONG_TRACKS tracks of the same number of steps
   (1-255), a step a quarter of a beat. A track is a voice (0-23, or
   SONG_KIT_V for drums: as many tracks as the most drums a step hits)
   and its steps: a note (two bytes, as mb's), a hold (both $FF: the note
   goes on), or a rest (both 0: let go); with wide, each step also has a
   d (as mb's). Names are up to SONG_NAME characters, compared exactly.

   song_find: the pattern named so, or SONG_NONE.
   song_begin: a new pattern (or one replacing that name) of ntr tracks
     and steps steps, its drums need (kit_need's bits); SONG_OK, or
     SONG_E_ROOM (not in the store), SONG_E_PATTERNS (16 already),
     SONG_E_DRUMS (more than SONG_KIT_SLOTS drums in all). Then for
     each track song_voice, then song_step for each of its steps in
     order (tracks may take turns: each has its own place), and
     song_end, which stores it (and starts it again if it was playing).
   song_erase: pattern p out, or all (SONG_NONE); a song stops first.
   song_name: pattern p's name (in SONG_BANK). */
enum { SONG_OK, SONG_E_ROOM, SONG_E_PATTERNS, SONG_E_DRUMS };
uint8_t song_find(const char *name, uint8_t n);
uint8_t song_begin(const char *name, uint8_t n, uint8_t ntr, uint8_t steps, bool wide,
                   const uint8_t need[8]);
void song_voice(uint8_t t, uint8_t v);
void song_step(uint8_t t, uint8_t lo, uint8_t hi, uint8_t d);
void song_end(void);
void song_erase(uint8_t p);
const char *song_name(uint8_t p);

/* ---- playing (song.c, in SONG_BANK) ----
   song_pool: the kit's FM channels for a song of list's n patterns (and
     the one playing): those of 0-5 their tracks don't use; then the
     program calls song_levels (SONG_KIT_BANK), then song_play, which
     plays them once or (loop) over and over, after the pattern playing
     if a song plays.
   song_stop: now. song_tempo: beats a minute, 20-300 (120 at first).
   song_mute: voice v's track (0-23, or SONG_KIT_V) silent, or not.
   song_next: on to the next pattern at the next beat.
   song_fade: the song fades out over t 60ths, then stops (0: at once);
     a song_play meanwhile waits for the end, then starts at full volume.
   song_current: the pattern playing, or SONG_NONE; song_beat: its beat
     from 1, 0 if none. */
void song_pool(const uint8_t *list, uint8_t n);
void song_play(const uint8_t *list, uint8_t n, bool loop);
void song_stop(void);
void song_tempo(uint16_t bpm);
void song_mute(uint8_t v, bool mute);
void song_next(void);
void song_fade(uint16_t t);
uint8_t song_current(void);
uint8_t song_beat(void);

/* ---- the drum kit (song_kit.c, in SONG_KIT_BANK) ----
   A drum is a General MIDI percussion note, 25-87. A kit step plays it
   on the voice song_drum_map gave it (the step's note there), else as
   the ROM's FM drum on one of kit_pool's channels.
   song_drums: the drums kit_need names copied from the ROM, for the
     task to load (call after song_end); false if more than
     SONG_KIT_SLOTS. song_drum_map: drum g on voice v at pitch lo, hi
     (as a step's), or (v SONG_NONE) the ROM's drum again; false if
     SONG_KIT_MAPS have voices already. song_levels: before a song
     plays (between song_pool and song_play), each FM instrument's
     levels noted again, the kit's channels given back their instruments.
   song_kit_back: channel ch is the program's again: x16-kit/fm's
     FMV_CLAIM hook (the program's fm_config.h names it). */
#define SONG_KIT_SLOTS 10
#define SONG_KIT_MAPS 12
#define SONG_KIT_CHANNELS 6
/* song_drum (song_drums.c, in SONG_NAMES_BANK or SONG_BANK): the drum
   named s (n characters, in lower case: kick snare rim clap hat
   pedalhat openhat crash ride splash tom1-tom6 cowbell tambourine shaker
   bongo conga woodblock claves triangle, or drum25 to drum87), or 0 */
uint8_t song_drum(const char *s, uint8_t n);
bool song_drums(void);
bool song_drum_map(uint8_t g, uint8_t v, uint8_t lo, uint8_t hi);
void song_levels(void);
void song_kit_back(uint8_t ch);

/* ---- the 60 Hz tasks ----
   song_task (song_task.S, SONG_BANK mapped): a frame of the song, its
   notes into the mailbox. song_events (song_events.S, SONG_KIT_BANK
   mapped): the mailbox's notes played, before psgv_task and fmv_task.
   Both use A and X, and keep Y. */
void song_task(void);
void song_events(void);

#if !defined(__mos__)
/* song_host.c: a frame of both (the program calls it once a 60th as it
   waits, before psgv_host_tick and fmv_host_tick); a trace of the kit's
   drums when true */
void song_host_tick(void);
extern bool song_host_trace;
#endif

#endif
