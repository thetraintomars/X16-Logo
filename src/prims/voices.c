/*
 * voices.c — the sound engine's voices, stage 1 (2026-12-23): SETWAVE
 * SETPULSE SETVOLUME SETPAN SETENVELOPE NOTE NOTEON NOTEOFF VOICEP and
 * .VOICELEVEL; SETINSTRUMENT and the FM voices (2026-12-23). Code bank BANK_VOICES (22). Portable: it keeps each
 * voice's settings, works out pitches and the envelope's rates, and
 * hands notes to the platform's voices (hal.h voice_*), which play them
 * in the background, a frame at a time. Ours: UCBLogo has no sound
 * beyond TONE.
 *
 * Voices 1-16 are the PSG's. TONE plays on voice 16 and BGTONE on 15,
 * so 1-14 are free for these; using 15 or 16 as well works, but the two
 * will cut into each other.
 *
 * Voices 17-24 (FM, 2026-12-23) are the YM2151's 8 channels: each plays
 * an instrument, SETINSTRUMENT voice n (a ROM patch 0-162, as
 * INSTRUMENT; GM order for 0-127, drums from 128) or SETINSTRUMENT
 * voice [26 numbers] (one of your own, in the ROM's patch format), with
 * the instrument's own envelope. SETVOLUME, SETPAN, NOTE, NOTEON, NOTEOFF
 * and VOICEP work on them as on the PSG's; SETWAVE, SETPULSE,
 * SETENVELOPE and .VOICELEVEL are the PSG's only. PLAY has voice 24 and
 * BGPLAY 23, so 17-22 are free. An FM voice's pitch is C#0 to C8 (Hz
 * from 18 to 4186); VOICEP is TRUE until the note is let go,
 * though the instrument may ring on a little.
 *
 * SETWAVE voice wave: "square, "triangle, "saw or "noise. SETPULSE voice
 * width: a square wave's pulse, 0-63 (63, the start, is an even square;
 * smaller is thinner and buzzier). SETVOLUME voice 0-63 (63 at the
 * start). SETPAN voice "left, "right or "both (the start). SETENVELOPE
 * voice [attack decay sustain release]: attack, decay and release in
 * 60ths of a second (0-32767), sustain a volume 0-63 that scales with
 * SETVOLUME; at the start [0 0 63 0], an organ: on at once at full
 * volume, off at once at the end.
 *
 * NOTE voice pitch length plays one note for length 60ths (0 plays
 * nothing) and returns at once; the voice's envelope shapes it, so its
 * release comes after the length. NOTEON voice pitch starts a note held
 * until NOTEOFF voice. A new note on a voice cuts the one playing.
 * VOICEP voice (VOICE? voice) is TRUE until the voice's note, release
 * and all, has ended. .VOICELEVEL voice is how loud it is now, 0-63
 * (for tests). QUIET and the STOP key silence every voice.
 *
 * A pitch is a number of Hz (1-24411) or a note name: a letter A-G,
 * then + (sharp, or #) or - (flat), any number of them, then the
 * octave 0-8 (4 if left out). C4 is middle C, A4 440 Hz, as in PLAY.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank22.text" rodata = ".bank22.rodata"
#define VSET __attribute__((section(".bank22.data.vset")))
#else
#define VSET
#endif

#include "core/bank.h"
#include "core/divide.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "prims/song.h"

/* each voice's settings (the start: square, even, full, both, organ) */
static VSET uint8_t vs_wave[VOICES] = {0};          /* VOICE_PULSE ... */
static VSET uint8_t vs_width[VOICES] = {
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63};
static VSET uint8_t vs_vol[VOICES] = {
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63};
static VSET uint16_t vs_att[VOICES] = {0}, vs_dec[VOICES] = {0},
    vs_rel[VOICES] = {0};
static VSET uint8_t vs_sus[VOICES] = {
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63};

#if defined(HAL_X16)
#define SEI() __asm__ volatile("sei")
#define CLI() __asm__ volatile("cli")
#else
#define SEI() ((void)0)
#define CLI() ((void)0)
#endif


/* input i: a voice number 1-24, as 0-23 (16 and up: FM) */
static uint8_t arg_voice(uint8_t i)
{
    int32_t v = arg_int(i);
    if (v < 1 || v > VOICES + FM_VOICES)
        err_bad_input(pargs[i]);
    return (uint8_t)(v - 1);
}

/* input i: a PSG voice 1-16, as 0-15 */
static uint8_t arg_psg(uint8_t i)
{
    uint8_t v = arg_voice(i);
    if (v >= VOICES)
        err_bad_input(pargs[i]);
    return v;
}

/* input i: an FM voice 17-24, as its channel 0-7 */
static uint8_t arg_fm(uint8_t i)
{
    uint8_t v = arg_voice(i);
    if (v < VOICES)
        err_bad_input(pargs[i]);
    return (uint8_t)(v - VOICES);
}

/* input i: a whole number lo..hi */
static uint16_t arg_range(uint8_t i, int32_t lo, int32_t hi)
{
    int32_t n = arg_int(i);
    if (n < lo || n > hi)
        err_bad_input(pargs[i]);
    return (uint16_t)n;
}

/* input i as text in txt_a, lower case; its length */
static uint8_t arg_lower(uint8_t i)
{
    if (!is_word(pargs[i]) || num_is_number_obj(pargs[i]))
        err_bad_input(pargs[i]);
    uint8_t n = arg_text(i, txt_a);
    for (uint8_t k = 0; k < n; ++k)
        if (txt_a[k] >= 'A' && txt_a[k] <= 'Z')
            txt_a[k] = (char)(txt_a[k] + 32);
    return n;
}

static bool is_text(uint8_t n, const char *s)
{
    uint8_t k = 0;
    for (; s[k]; ++k)
        if (k >= n || txt_a[k] != s[k])
            return false;
    return k == n;
}

/* a rate covering span (a volume, 0-63) in t ticks; at once for 0 */
static uint16_t rate(uint8_t span, uint16_t t)
{
    if (t == 0)
        return VOICE_NOW;
    uint16_t r = udiv16((uint16_t)span << 8, t);
    return r ? r : 1;
}

/* start a note on voice v, of input i's pitch: ticks long (0: held) */
static void start(uint8_t v, uint8_t i, uint16_t ticks)
{
    if (v >= VOICES) {
        uint16_t m = pitch_far(pargs[i], PITCH_FM);
        fmv_start((uint8_t)(v - VOICES), (uint8_t)m, (uint8_t)(m >> 8), ticks);
        return;
    }
    voice_start(v, pitch_far(pargs[i], PITCH_PSG), ticks);
}

/* voice v's envelope from its settings, for its next notes (NOTE's and
   the song's): worked out here, once, so the platform only copies it */
static void shape(uint8_t v)
{
    uint8_t peak = vs_vol[v];
    /* sustain * peak / 63, about (one short, rarely), without a divide (an 8-bit divide
       pulls a runtime routine into resident RAM): x/63 = (x + x/64)/64 */
    uint16_t x = (uint16_t)vs_sus[v] * peak;
    uint8_t sus = (uint8_t)((x + (x >> 6) + 32) >> 6);
    voice_shape(v, peak, sus, rate(peak, vs_att[v]),
                rate((uint8_t)(peak - sus), vs_dec[v]), rate(peak, vs_rel[v]));
}

obj p_setwave(void)
{
    uint8_t v = arg_psg(0);
    uint8_t n = arg_lower(1);
    uint8_t w;
    if (is_text(n, BSTR("square")))
        w = VOICE_PULSE;
    else if (is_text(n, BSTR("triangle")))
        w = VOICE_TRIANGLE;
    else if (is_text(n, BSTR("saw")))
        w = VOICE_SAW;
    else if (is_text(n, BSTR("noise")))
        w = VOICE_NOISE;
    else
        err_bad_input(pargs[1]);
    vs_wave[v] = w;
    voice_wave(v, w, vs_width[v]);
    return NOVALUE;
}

obj p_setpulse(void)
{
    uint8_t v = arg_psg(0);
    vs_width[v] = (uint8_t)arg_range(1, 0, 63);
    voice_wave(v, vs_wave[v], vs_width[v]);
    return NOVALUE;
}

obj p_setvolume(void)
{
    uint8_t v = arg_voice(0);
    uint8_t n = (uint8_t)arg_range(1, 0, 63);
    if (v >= VOICES)
        fmv_volume((uint8_t)(v - VOICES), n);
    else {
        vs_vol[v] = n;
        shape(v);
    }
    return NOVALUE;
}

obj p_setpan(void)
{
    uint8_t v = arg_voice(0);
    uint8_t n = arg_lower(1);
    uint8_t p;
    if (is_text(n, BSTR("left")))
        p = VOICE_LEFT;
    else if (is_text(n, BSTR("right")))
        p = VOICE_RIGHT;
    else if (is_text(n, BSTR("both")))
        p = VOICE_LEFT | VOICE_RIGHT;
    else
        err_bad_input(pargs[1]);
    if (v >= VOICES)
        fmv_pan((uint8_t)(v - VOICES), p);
    else
        voice_pan(v, p);
    return NOVALUE;
}

obj p_setenvelope(void)
{
    uint8_t v = arg_psg(0);
    obj l = pargs[1];
    int32_t e[4];
    uint8_t n = 0;
    if (!is_list(l))
        err_bad_input(l);
    for (; l != NIL; l = cdr(l)) {
        obj x = car(l);
        if (n == 4 || !IS_FIX(x))
            err_bad_input(pargs[1]);
        e[n] = fixval(x);
        if (e[n] < 0 || e[n] > (n == 2 ? 63 : 32767))
            err_bad_input(pargs[1]);
        ++n;
    }
    if (n != 4)
        err_bad_input(pargs[1]);
    vs_att[v] = (uint16_t)e[0];
    vs_dec[v] = (uint16_t)e[1];
    vs_sus[v] = (uint8_t)e[2];
    vs_rel[v] = (uint16_t)e[3];
    shape(v);
    return NOVALUE;
}

obj p_note(void)
{
    uint8_t v = arg_voice(0);
    pitch_far(pargs[1], PITCH_CHECK);   /* its mistakes first, even for a length of 0 */
    uint16_t t = arg_range(2, 0, 65535);
    if (t)
        start(v, 1, t);
    return NOVALUE;
}

obj p_noteon(void)
{
    uint8_t v = arg_voice(0);
    start(v, 1, 0);
    return NOVALUE;
}

obj p_noteoff(void)
{
    uint8_t v = arg_voice(0);
    if (v >= VOICES)
        fmv_release((uint8_t)(v - VOICES));
    else
        voice_release(v);
    return NOVALUE;
}

obj p_voicep(void)
{
    uint8_t v = arg_voice(0);
    return truth_obj(v >= VOICES ? fmv_busy((uint8_t)(v - VOICES)) : voice_busy(v));
}

/* .VOICELEVEL voice: a PSG voice's level now; an FM voice's volume, if a
   note sounds (for tests) */
obj p_dotvoicelevel(void)
{
    uint8_t v = arg_voice(0);
    return mkfix(v < VOICES ? voice_level(v) : fmv_level((uint8_t)(v - VOICES)));
}

/* input i, a list of 26 numbers, into fmv_own (hal.h): the ROM's patch
   format, each 0-255; numeric words too, as READLIST gives them from a
   file. A bad member is named in the error, a wrong length shows the
   list. */
static void own_patch(uint8_t i)
{
    obj l = pargs[i], all = l;
    uint8_t n = 0;
    for (; l != NIL; l = cdr(l)) {
        if (n == FM_PATCH_BYTES)
            break;
        pargs[i] = car(l);   /* each member read as an input: a mistake names it */
        fmv_own[n++] = (uint8_t)arg_range(i, 0, 255);
    }
    pargs[i] = all;   /* the input again (nothing allocates meanwhile) */
    if (n != FM_PATCH_BYTES || l != NIL)
        err_bad_input(all);
}

/* SETINSTRUMENT voice n: a ROM instrument, 0 to FM_PATCHES-1.
   SETINSTRUMENT voice [26 numbers] (2026-12-25): one of your own */
obj p_setinstrument(void)
{
    uint8_t ch = arg_fm(0);
    if (!is_list(pargs[1])) {
        fmv_instrument(ch, (uint8_t)arg_range(1, 0, FM_PATCHES - 1));
        return NOVALUE;
    }
    own_patch(1);
    fmv_own_load(ch);
    return NOVALUE;
}

/* INSTRUMENT n or [26 numbers] (moved here from prims/sound.c,
   2026-12-25): PLAY's and BGPLAY's instrument, which is SETINSTRUMENT on
   their voices, 24 and 23; PLAY's first note then keeps it (hal.h
   fm_chosen) */
obj p_instrument(void)
{
    if (is_list(pargs[0])) {
        own_patch(0);
        fmv_own_load(FM_CHANNEL);
        fmv_own_load(FM_BG_CHANNEL);
    } else {
        uint8_t n = (uint8_t)arg_range(0, 0, FM_PATCHES - 1);
        fmv_instrument(FM_CHANNEL, n);
        fmv_instrument(FM_BG_CHANNEL, n);
    }
    fm_chosen = 1;
    return NOVALUE;
}

/* SETWOBBLE speed, (SETWOBBLE speed wave) (2026-12-23): the YM2151's
   LFO, which every FM voice shares: how fast it wobbles, 0-52 a second
   (whole numbers; the chip's nearest), and its wave: "triangle (at the
   start), "saw, "square or "random. SETVIBRATO voice 0-7 and SETTREMOLO
   voice 0-3: how much an FM voice's pitch or volume follows it (0: not
   at all; vibrato's 7 is about 7 semitones each way). Only FM voices,
   17-24: VERA's PSG has nothing of the kind. A voice wobbles only as
   these say, whatever its instrument (some have a wobble of their own,
   which Logo turns off). The chip's work is x16/lfo.c's (hal.h
   fmv_lfo). */
static VSET uint8_t wob_wave = 2;

obj p_setwobble(void)
{
    uint8_t speed = (uint8_t)arg_range(0, 0, 52);
    if (pargc > 1) {
        uint8_t n = arg_lower(1);
        if (is_text(n, BSTR("saw")))
            wob_wave = 0;
        else if (is_text(n, BSTR("square")))
            wob_wave = 1;
        else if (is_text(n, BSTR("triangle")))
            wob_wave = 2;
        else if (is_text(n, BSTR("random")))
            wob_wave = 3;
        else
            err_bad_input(pargs[1]);
    }
    fmv_lfo(FMV_WOBBLE, speed, wob_wave);
    return NOVALUE;
}

obj p_setvibrato(void)
{
    uint8_t ch = arg_fm(0);
    fmv_lfo(FMV_VIBRATO, ch, (uint8_t)arg_range(1, 0, 7));
    return NOVALUE;
}

obj p_settremolo(void)
{
    uint8_t ch = arg_fm(0);
    fmv_lfo(FMV_TREMOLO, ch, (uint8_t)arg_range(1, 0, 3));
    return NOVALUE;
}

/* SETDRUM drum voice pitch: the kit plays that drum on that voice, at
   that pitch, as a song's note there (2026-12-23); (SETDRUM drum): the
   ROM's FM drum again. Up to 12 drums can have voices of their own. */
obj p_setdrum(void)
{
    uint8_t g = drum_of(pargs[0]);
    if (!g || g == DRUM_KIT)
        err_bad_input(pargs[0]);
    uint8_t v = 0xFF, lo = 0, hi = 0;
    if (pargc > 1) {
        v = arg_voice(1);
        if (pargc < 3)
            err_bad_input(pargs[1]);   /* a voice needs a pitch */
        uint16_t w = pitch_far(pargs[2], v < VOICES ? PITCH_PSG : PITCH_KEY);
        lo = (uint8_t)w;
        hi = (uint8_t)(w >> 8);
    }
    uint8_t m = 0;   /* its entry, or a free one */
    while (m < KIT_MAPS && kit_mg[m] != g)
        ++m;
    if (m == KIT_MAPS && v != 0xFF)
        for (m = 0; m < KIT_MAPS && kit_mg[m]; ++m)
            ;
    if (m == KIT_MAPS) {
        if (v == 0xFF)
            return NOVALUE;   /* the ROM's already */
        err_simple(0, BSTR("Too many drums on voices (12)"));
    }
    SEI();
    kit_mg[m] = v == 0xFF ? 0 : g;
    kit_mv[m] = v;
    kit_mlo[m] = lo;
    kit_mhi[m] = hi;
    CLI();
    return NOVALUE;
}

/* the songs' primitives (prims/song.c, bank 23): stubs here, as the
   primitive table can't name bank 23 */
/* (then the ROM's FM drums its kit uses, copied for the voices' task) */
static bool needed(uint8_t g)
{
    g = (uint8_t)(g - 25);
    return kit_need[g >> 3] & (1u << (g & 7));
}

/* the slot drum g is copied into, or KIT_SLOTS */
static uint8_t slot_of(uint8_t g)
{
    uint8_t s = 0;
    while (s < KIT_SLOTS && kit_sg[s] != g)
        ++s;
    return s;
}

obj p_pattern(void)
{
    obj r = song_op(SOP_PATTERN);
    for (uint8_t g = 25; g <= 87; ++g) {
        if (!needed(g) || slot_of(g) < KIT_SLOTS)
            continue;   /* not used, or copied already */
        uint8_t s = slot_of(0);   /* a free slot, or one no pattern uses now */
        for (uint8_t t = 0; s == KIT_SLOTS && t < KIT_SLOTS; ++t)
            if (!needed(kit_sg[t]))
                s = t;
        if (s == KIT_SLOTS)
            err_simple(0, BSTR("Too many different drums (10)"));
        SEI();
        kit_sg[s] = 0;   /* the task leaves it alone meanwhile */
        for (uint8_t c = 0; c < KIT_CHANNELS; ++c)
            if (kit_ch[c] == s)
                kit_ch[c] = 0xFF;
        CLI();
        fmv_kit_copy(s, g);
        kit_sg[s] = g;
    }
    return r;
}


/* the songs' primitives (prims/song.c, bank 23): stubs here, as the
   primitive table can't name bank 23 */
/* (then the ROM's FM drums its kit uses, copied for the voices' task) */
/* (first the kit's channels, then the FM instruments' levels, for the
   steps' volumes: a voice with a track gets its instrument back if the
   kit had loaded a drum on it) */
static obj song(uint8_t op)
{
    song_op(SOP_KITPOOL);
    fmv_levels();
    return song_op(op);
}
obj p_playsong(void) { return song(SOP_PLAYSONG); }
obj p_loopsong(void) { return song(SOP_LOOPSONG); }
obj p_stopsong(void) { return song_op(SOP_STOPSONG); }
obj p_songp(void) { return song_op(SOP_SONGP); }
obj p_settempo(void) { return song_op(SOP_SETTEMPO); }
obj p_mute(void) { return song_op(SOP_MUTE); }
obj p_unmute(void) { return song_op(SOP_UNMUTE); }
obj p_nextpattern(void) { return song_op(SOP_NEXTPATTERN); }
obj p_currentpattern(void) { return song_op(SOP_CURRENT); }
obj p_beatnumber(void) { return song_op(SOP_BEATNUMBER); }
obj p_fade(void) { return song_op(SOP_FADE); }
obj p_erasepattern(void) { return song_op(SOP_ERASE); }
obj p_erasepatterns(void) { return song_op(SOP_ERASEALL); }
