/* song.h — songs (the sound engine, stage 2: 2026-12-23): patterns
 * played in the background from the 60 Hz interrupt, on x16-kit/song
 * (its song.h; Logo's settings src/song_config.h), which plays them and
 * keeps the store. Logo's own is the notation: prims/song.c, in code
 * bank 23 (BANK_SONG) with the kit's player, reads PATTERN's lists and
 * the rest; its primitives are reached through song_op (far.c), as the
 * primitive table's bank field has no room for bank 23.
 */
#ifndef LOGO_SONG_H
#define LOGO_SONG_H

#include "core/obj.h"
/* x16-kit/song's (by <>: "song.h" here would be this file); sg_on,
   sg_beats, mb, sg_fade, kit_pool, kit_need, SONG_KIT_V ... */
#include <song.h>

enum {   /* song_op's op: one per primitive */
    SOP_PATTERN, SOP_PLAYSONG, SOP_LOOPSONG, SOP_STOPSONG, SOP_SONGP,
    SOP_SETTEMPO, SOP_MUTE, SOP_UNMUTE, SOP_NEXTPATTERN, SOP_CURRENT,
    SOP_BEATNUMBER, SOP_FADE, SOP_KITPOOL, SOP_ERASE, SOP_ERASEALL,
};
obj song_op(uint8_t op);         /* resident (far.c): into bank 23 */
obj song_dispatch(uint8_t op);   /* bank 23 */

/* The drum kit (2026-12-23): a pattern's kit track [kit step ...] is
   stored as one or more tracks on SONG_KIT_V, as many as the most drums
   a step hits; a step there is a drum (its General MIDI number, 25-87,
   then 1) or a hold. The kit's voices' task plays it (x16-kit/song).
   Logo's: the drums' names. */
#define KIT_DRUMS 63   /* 25-87 */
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

#endif
