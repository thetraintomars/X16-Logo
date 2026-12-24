/* song.h — songs (the sound engine, stage 2: 2026-12-23): patterns
 * played in the background from the 60 Hz interrupt. prims/song.c is
 * portable and in code bank 23 (BANK_SONG) with the patterns; its
 * primitives are reached through song_op (far.c), as the primitive
 * table's bank field has no room for bank 23. On the X16 the player is
 * x16/songirq.s, which hands each note to the voices' task through
 * golden RAM (mb_*); on the host it is song_tick, here, which gives
 * them to the voices at once (hal_host.c voice_event).
 */
#ifndef SONG_H
#define SONG_H

#include "core/obj.h"

enum {   /* song_op's op: one per primitive */
    SOP_PATTERN, SOP_PLAYSONG, SOP_LOOPSONG, SOP_STOPSONG, SOP_SONGP,
    SOP_SETTEMPO, SOP_MUTE, SOP_UNMUTE, SOP_NEXTPATTERN, SOP_CURRENT,
    SOP_BEATNUMBER, SOP_FADE, SOP_KITPOOL, SOP_ERASE, SOP_ERASEALL,
};
obj song_op(uint8_t op);         /* resident (far.c): into bank 23 */
obj song_dispatch(uint8_t op);   /* bank 23 */

/* golden RAM on the X16 ($04A0-$04E6, memmap.h): sg_on 1 while a song
   plays (QUIET and STOP clear it: voices_quiet); sg_beats counts its
   beats, for WHEN [beat]; mb_n bytes of notes in mb, 4 each: the voice
   0-23 (+$80: let it go), then its pitch (PSG: the frequency word; FM:
   the key code, then the key fraction register + 1), then d, how much
   quieter than the voice's volume (63 - the step's volume; 0: none;
   $FF with a let go: cut, silent at once). sg_fade: FADE's, how much
   quieter the song's notes are now (0-63) */
#define SONG_MB 16
extern volatile uint8_t sg_on, sg_beats, mb_n, mb[SONG_MB * 4], sg_fade;

/* The drum kit (2026-12-23). A pattern's kit track is stored as one or
   more tracks on voice KIT_V (one more than the last voice), as many as
   the most drums a step hits; a step there is a drum (its General MIDI
   number, 25-87, then 1) or a hold. The voices' task plays a kit note
   on the voice SETDRUM gave the drum, or as the ROM's FM drum on one of
   kit_pool's FM channels (bit c: channel c, voice 17 + c), the free
   ones of 17-22 that the song doesn't use. kit_need (bit g - 25): the
   drums the stored patterns use, which the PATTERN stub copies out of
   the ROM (fmv_kit_need). Golden RAM on the X16: $04E7, $04E8-$04EF. */
#define KIT_V 24
#define KIT_DRUMS 63   /* 25-87 */
extern volatile uint8_t kit_pool, kit_need[8];
#define DRUM_KIT 0xFF
/* resident (far.c), into prims/drums.c (bank 24): x's drum, 25-87, 0
   if none, DRUM_KIT for the word kit; a kit track's step (its drums in
   txt_a, how many; in the high byte 64 - its volume, 0: none); x as a
   pitch: PITCH_CHECK (its mistakes), _PSG (the frequency word), _FM (an
   FM voice's MIDI note | 64ths above it << 8), _KEY (an FM step: key
   code | (key fraction register + 1) << 8) */
uint8_t drum_of(obj x);
uint16_t kit_step(obj x);
enum { PITCH_CHECK, PITCH_PSG, PITCH_FM, PITCH_KEY };
uint16_t pitch_far(obj x, uint8_t kind);

#if !defined(HAL_X16)
void song_tick(void);   /* the host's player: a frame (hal_host.c) */
void voice_event(uint8_t v, uint8_t lo, uint8_t hi, uint8_t d);   /* hal_host.c */
#endif

#endif
