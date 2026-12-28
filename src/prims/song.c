/*
 * song.c — songs, the sound engine's stage 2 (2026-12-23): PATTERN
 * PLAYSONG LOOPSONG STOPSONG SONGP/SONG? SETTEMPO MUTE UNMUTE NEXTPATTERN
 * CURRENTPATTERN BEATNUMBER FADE (WHEN [beat] is when.c's). Code bank 23
 * (BANK_SONG), with the patterns; reached through song_op (song.h).
 * Ours: UCBLogo has no music.
 *
 * PATTERN "name [tracks] defines a pattern (or replaces one): a list of
 * up to 8 tracks, each a voice (1-24) and then its steps, all tracks the
 * same number of steps (1-255). A step is a pitch (a note name such as
 * c4 or f+3, or Hz), - to hold the note going, or . to let it go and be
 * silent; or a list of a pitch and its volume, 0-63, for a note louder
 * or softer than the rest (2026-12-23): [c4 63] is the voice's own
 * volume (SETVOLUME's), [c4 40] 23 steps quieter. A step is a quarter
 * of a beat. The voices play as for NOTE: the PSG's with their wave and
 * envelope, FM ones their instrument.
 *
 *   pattern "verse [[17 c4 - e4 - g4 - e4 -] [20 c2 - - - g1 - - -]]
 *   pattern "drums [[1 [c2 63] . [c2 30] . [c2 45] . [c2 30] .]]
 *
 * PLAYSONG [names] plays the patterns in order in the background, once;
 * LOOPSONG [names] over and over. Either, while a song plays, starts
 * when the pattern playing ends. STOPSONG stops it now (QUIET and STOP
 * do too); SONGP (SONG?) is TRUE while one plays. SETTEMPO bpm (20-300,
 * 120 at the start) works while it plays. MUTE voice silences that
 * voice's track until UNMUTE voice. NEXTPATTERN moves on to the next
 * pattern at the next beat. CURRENTPATTERN is the name of the pattern
 * playing ([] if none), BEATNUMBER its beat, from 1 (0 if none).
 *
 * FADE 60ths (2026-12-23) fades the song out over that time, then stops
 * it (FADE 0: at once); a FADE while fading fades the rest over the new
 * time. Only the song's notes fade (a PSG level and an FM attenuation
 * lowered by the same, 0 to 63, as a step's volume). A PLAYSONG or
 * LOOPSONG meanwhile waits for the fade's end and then starts at full
 * volume: fade one tune out, the next comes in. SONGP is TRUE until
 * the end.
 *
 * At the end of a pattern the voices the next pattern doesn't use are let
 * go; one it uses carries on, so a - at the start of the next holds the
 * note across (2026-12-23; before, every voice was let go). The song's
 * end lets them all go. A voice used by a song and by NOTE as well is
 * cut by each.
 *
 * The drum kit (2026-12-23): a track [kit step ...], one a pattern, of
 * drums by name (prims/drums.c), several to a step ([kick hat], [snare
 * 30]), is stored as a track on KIT_V for each drum a step can hit
 * (song.h); the voices' task plays them (SETDRUM's voice, or the ROM's
 * FM drum on a kit channel). PATTERN refuses more than KIT_SLOTS
 * different drums in all the patterns; PLAYSONG and LOOPSONG work out
 * the kit's channels, kit_pool; MUTE "kit mutes it.
 *
 * How it plays: PATTERN turns the lists into x16-kit/song's table (a
 * step is 2 bytes: PSG frequency word, or FM key code and fraction; 0 0
 * a rest, $FF $FF a hold; then, in a pattern with any volumes, a third,
 * d: 63 - the volume, 0 for a step without one), so the interrupt never
 * reads Logo's lists; the kit plays it (2026-12-28: this file was the
 * player too until then). Up to 16 patterns, in the store after this
 * bank's code (src/song_config.h).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank23.text" rodata = ".bank23.rodata"
#define SDATA __attribute__((section(".bank23.data.song")))
#else
#define SDATA
#endif

#include "prims/song.h"

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"

/* x's text, lower case, in txt_a; its length (0 if too long for a name) */
static uint8_t name_text(obj x)
{
    if (!is_word(x))
        err_bad_input(x);
    uint8_t n = obj_text(x, txt_a);
    for (uint8_t k = 0; k < n; ++k)
        if (txt_a[k] >= 'A' && txt_a[k] <= 'Z')
            txt_a[k] = (char)(txt_a[k] + 32);
    return n;
}

/* the pattern named x, or SONG_NONE */
static uint8_t find_obj(obj x)
{
    uint8_t n = name_text(x);
    return song_find(txt_a, n);
}

/* x, a whole number lo-hi (all of 0-32767) */
__attribute__((noinline)) static uint16_t int_of(obj x, uint16_t lo, uint16_t hi)
{
    num nv;
    int32_t v;
    if (!num_of(x, &nv) || !num_to_int(&nv, &v) || (uint32_t)v > 32767u
        || (uint16_t)v < lo || (uint16_t)v > hi)
        err_bad_input(x);
    return (uint16_t)v;
}

static SDATA bool wide;   /* a step had a volume (tracks' first pass) */
static SDATA uint8_t st_lo, st_hi, st_d;   /* a step, as the kit stores it */

/* step x of a track on voice v (0-23): its 2 bytes in st_lo, st_hi, and
   its volume's d in st_d */
__attribute__((noinline)) static void step_of(obj x, uint8_t v)
{
    obj step = x;
    bool vol = is_list(x);
    st_d = 0;
    if (vol) {   /* [pitch volume] */
        if (x == NIL || cdr(x) == NIL || cdr(cdr(x)) != NIL)
            err_bad_input(x);
        st_d = (uint8_t)(63 - int_of(car(cdr(x)), 0, 63));
        x = car(x);
        wide = true;
    }
    if (is_word(x) && !num_is_number_obj(x)) {
        uint8_t n = obj_text(x, txt_a);
        if (n == 1 && (txt_a[0] == '-' || txt_a[0] == '.')) {
            if (vol)
                err_bad_input(step);   /* a volume is a note's */
            st_lo = st_hi = txt_a[0] == '-' ? 0xFF : 0;
            return;
        }
    }
    uint16_t w = pitch_far(x, v < VOICES ? PITCH_PSG : PITCH_KEY);
    st_lo = (uint8_t)w;
    st_hi = (uint8_t)(w >> 8);
}

/* track tr's first item is the word kit */
static bool is_kit(obj tr) { return drum_of(car(tr)) == DRUM_KIT; }

/* kit step x: its drums in kit_g (kit_step's), how many (0: - or .), and
   its volume's d in st_d */
static SDATA uint8_t kit_g[SONG_TRACKS], pat_need[8];   /* (and the pattern's drums) */
static void need_bit(uint8_t *b, uint8_t g)
{
    g = (uint8_t)(g - 25);
    b[g >> 3] |= (uint8_t)(1u << (g & 7));
}
__attribute__((noinline)) static uint8_t kit_step_of(obj x)
{
    uint16_t r = kit_step(x);
    uint8_t h = (uint8_t)r;
    for (uint8_t k = 0; k < h; ++k) {
        kit_g[k] = (uint8_t)txt_a[k];
        need_bit(pat_need, kit_g[k]);
    }
    st_d = 0;
    if (r >> 8) {
        st_d = (uint8_t)((r >> 8) - 1);
        wide = true;
    }
    return h;
}

/* a kit track's tracks: the most drums a step hits (at least 1) */
static uint8_t kit_lanes(obj tr)
{
    uint8_t m = 1;
    for (obj s = cdr(tr); s != NIL; s = cdr(s)) {
        uint8_t h = kit_step_of(car(s));
        if (h > m)
            m = h;
    }
    return m;
}

/* PATTERN's tracks: checked (and every step worked out) when out is
   false, wide set if any has a volume, tr_n the tracks stored (a kit
   track is kit_lanes of them, on SONG_KIT_V); given to the kit's
   pattern (song_begin's) when true. The number of steps. */
static SDATA uint8_t tr_n;
static uint8_t tracks(obj l, bool out)
{
    uint8_t steps = 0;
    uint8_t t = 0;
    bool kit = false;
    for (obj tl = l; tl != NIL; tl = cdr(tl)) {
        obj tr = car(tl);
        if (!is_list(tr) || tr == NIL)
            err_bad_input(tr);
        uint8_t v = SONG_KIT_V, lanes = 1;
        if (is_kit(tr)) {
            if (kit)
                err_bad_input(tr);   /* one kit a pattern */
            kit = true;
            lanes = kit_lanes(tr);
        } else {
            v = (uint8_t)(int_of(car(tr), 1, VOICES + FM_VOICES) - 1);
            if (!out)
                for (obj u = l; u != tl; u = cdr(u))   /* one track a voice */
                    if (!is_kit(car(u))
                        && int_of(car(car(u)), 1, VOICES + FM_VOICES) - 1 == v)
                        err_bad_input(tr);
        }
        if (t + lanes > SONG_TRACKS)
            err_bad_input(l);
        uint8_t n = 0;
        if (out)
            for (uint8_t k = 0; k < lanes; ++k)
                song_voice((uint8_t)(t + k), v);
        for (obj s = cdr(tr); s != NIL; s = cdr(s)) {
            if (n == 255)
                err_bad_input(tr);
            uint8_t h = 0;
            if (v == SONG_KIT_V)
                h = kit_step_of(car(s));
            else
                step_of(car(s), v);
            if (out)
                for (uint8_t k = 0; k < lanes; ++k) {
                    if (v == SONG_KIT_V) {   /* a drum, 1; or a hold */
                        st_lo = k < h ? kit_g[k] : 0xFF;
                        st_hi = k < h ? 1 : 0xFF;
                    }
                    song_step((uint8_t)(t + k), st_lo, st_hi, st_d);
                }
            ++n;
        }
        if (n == 0 || (t && n != steps))
            err_bad_input(tr);   /* every track as long as the first */
        steps = n;
        t = (uint8_t)(t + lanes);
    }
    tr_n = t;
    return steps;
}

/* ERASEPATTERN "name, ERASEPATTERNS (all) (2026-12-24): a song playing
   stops first */
__attribute__((noinline)) static obj op_erase(bool all)
{
    uint8_t p = SONG_NONE;
    if (!all && (p = find_obj(pargs[0])) == SONG_NONE)
        err_bad_input(pargs[0]);
    song_erase(p);
    return NOVALUE;
}

static obj op_pattern(void)
{
    uint8_t n = name_text(pargs[0]);
    if (n == 0 || n > SONG_NAME)
        err_bad_input(pargs[0]);
    obj l = pargs[1];
    if (!is_list(l) || l == NIL)
        err_bad_input(l);
    wide = false;
    for (uint8_t k = 0; k < 8; ++k)
        pat_need[k] = 0;
    uint8_t steps = tracks(l, false);   /* every mistake first */
    n = name_text(pargs[0]);   /* (the steps used txt_a) */
    uint8_t e = song_begin(txt_a, n, tr_n, steps, wide, pat_need);
    if (e == SONG_E_ROOM)
        err_simple(0, BSTR("No room for that pattern"));
    if (e == SONG_E_DRUMS)
        err_simple(0, BSTR("Too many different drums (10)"));
    if (e == SONG_E_PATTERNS)
        err_simple(0, BSTR("Too many patterns (16)"));
    tracks(l, true);
    song_end();
    return NOVALUE;
}

/* PLAYSONG or LOOPSONG (start); SOP_KITPOOL: only the kit's channels for
   it, so the stub can give the song's FM voices their instruments back
   first (song_levels) */
static obj op_song(bool loop, bool start)
{
    obj l = pargs[0];
    uint8_t list[SONG_LIST];
    uint8_t n = 0;
    if (is_word(l))
        l = cons(l, NIL);
    if (!is_list(l) || l == NIL)
        err_bad_input(pargs[0]);
    for (; l != NIL; l = cdr(l)) {
        if (n == SONG_LIST)
            err_bad_input(pargs[0]);
        uint8_t p = find_obj(car(l));
        if (p == SONG_NONE)
            err_bad_input(car(l));
        list[n++] = p;
    }
    song_pool(list, n);
    if (start)
        song_play(list, n, loop);
    return NOVALUE;
}

static obj op_mute(bool mute)
{
    uint8_t v;
    if (drum_of(pargs[0]) == DRUM_KIT)
        v = SONG_KIT_V;   /* MUTE "kit */
    else
        v = (uint8_t)(int_of(pargs[0], 1, VOICES + FM_VOICES) - 1);
    song_mute(v, mute);
    return NOVALUE;
}

static obj op_current(void)
{
    uint8_t p = song_current();
    if (p == SONG_NONE)
        return NIL;
    const char *s = song_name(p);
    uint8_t k = 0;
    for (; s[k]; ++k)
        txt_a[k] = s[k];
    txt_a[k] = 0;
    return intern_cstr(txt_a);
}

BANKED_ENTRY obj song_dispatch(uint8_t op)
{
    switch (op) {
    case SOP_PATTERN:
        return op_pattern();
    case SOP_PLAYSONG:
        return op_song(false, true);
    case SOP_LOOPSONG:
        return op_song(true, true);
    case SOP_KITPOOL:
        return op_song(false, false);
    case SOP_STOPSONG:
        song_stop();
        return NOVALUE;
    case SOP_SONGP:
        return truth_obj(sg_on);
    case SOP_SETTEMPO:
        song_tempo(int_of(pargs[0], 20, 300));
        return NOVALUE;
    case SOP_MUTE:
        return op_mute(true);
    case SOP_UNMUTE:
        return op_mute(false);
    case SOP_NEXTPATTERN:
        song_next();
        return NOVALUE;
    case SOP_CURRENT:
        return op_current();
    case SOP_FADE:
        song_fade(int_of(pargs[0], 0, 32767));
        return NOVALUE;
    case SOP_ERASE:
        return op_erase(false);
    case SOP_ERASEALL:
        return op_erase(true);
    default:
        return mkfix(song_beat());
    }
}
