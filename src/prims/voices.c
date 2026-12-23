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
 * INSTRUMENT; GM order for 0-127, drums from 128), with the
 * instrument's own envelope. SETVOLUME, SETPAN, NOTE, NOTEON, NOTEOFF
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
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "hal/hal.h"
#include "prims/prims.h"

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

/* PSG frequency words of C8 .. B8; lower octaves halve them */
static const uint16_t oct8[12] = {11237, 11905, 12613, 13363, 14157, 14999,
                                  15891, 16836, 17837, 18898, 20022, 21212};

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

/* input i, a pitch: Hz (pt_hz) or a note name (pt_hz 0; semitone pt_s
   above C, 0-11, in octave pt_o, 0-8) */
static uint16_t pt_hz;
static uint8_t pt_s;
static int8_t pt_o;
static void arg_pitch(uint8_t i)
{
    obj x = pargs[i];
    if (num_is_number_obj(x)) {
        int32_t hz = arg_int(i);
        if (hz < 1 || hz > SND_MAX_HZ)
            err_bad_input(x);
        pt_hz = (uint16_t)hz;
        return;
    }
    pt_hz = 0;
    uint8_t n = arg_lower(i);
    /* semitones above C for a..g */
    static const uint8_t semi[7] = {9, 11, 0, 2, 4, 5, 7};
    if (n == 0 || txt_a[0] < 'a' || txt_a[0] > 'g')
        err_bad_input(x);
    int8_t s = (int8_t)semi[txt_a[0] - 'a'];
    uint8_t k = 1;
    for (; k < n && (txt_a[k] == '+' || txt_a[k] == '#' || txt_a[k] == '-'); ++k)
        s = (int8_t)(s + (txt_a[k] == '-' ? -1 : 1));
    int8_t o = 4;
    if (k < n) {
        if (k + 1 != n || txt_a[k] < '0' || txt_a[k] > '8')
            err_bad_input(x);
        o = (int8_t)(txt_a[k] - '0');
    }
    /* b+ is the next octave's c, c- the last one's b: folded once each
       way, not in a loop (LLVM makes the loop a divide, which pulls a
       runtime routine into resident RAM); a dozen sharps is a mistake */
    if (s >= 12) {
        s = (int8_t)(s - 12);
        ++o;
    }
    if (s < 0) {
        s = (int8_t)(s + 12);
        --o;
    }
    if (s < 0 || s >= 12 || o < 0 || o > 8)
        err_bad_input(x);
    pt_s = (uint8_t)s;
    pt_o = o;
}

/* the pitch as a PSG frequency word */
static uint16_t psg_word(void)
{
    if (pt_hz)
        return SND_FREQ_WORD(pt_hz);
    uint8_t sh = (uint8_t)(8 - pt_o);
    uint16_t f = oct8[pt_s];
    return sh ? (uint16_t)((f + (1u << (sh - 1))) >> sh) : f;
}

/* the pitch as a MIDI note for an FM voice (pt_frac: 64ths above it);
   input i is the mistake if the FM voices can't reach it */
static uint8_t pt_frac;
static uint8_t fm_note(uint8_t i)
{
    pt_frac = 0;
    if (pt_hz) {
        /* Hz to a frequency word 1024 times over, doubled up into the
           table's octave (8) to find the octave, then the semitone and
           the fraction between it and the next */
        uint32_t f = (uint32_t)pt_hz * 2749u;
        int8_t o = 8;
        while (f < ((uint32_t)oct8[0] << 10)) {
            f <<= 1;
            if (--o < 0)
                err_bad_input(pargs[i]);
        }
        uint16_t w = (uint16_t)(f >> 10);
        if (w >= 2u * oct8[0])
            err_bad_input(pargs[i]);
        uint8_t s = 11;
        while (w < oct8[s])
            --s;
        uint16_t lo = oct8[s], hi = s == 11 ? 2u * oct8[0] : oct8[s + 1];
        pt_frac = (uint8_t)((uint16_t)((w - lo) << 5) / (uint16_t)((hi - lo) >> 1));
        if (pt_frac > 63)
            pt_frac = 63;
        pt_s = s;
        pt_o = o;
    }
    uint8_t m = (uint8_t)(12 * (pt_o + 1) + pt_s);
    if (m < FM_MIDI_LO || m > FM_MIDI_HI || (m == FM_MIDI_HI && pt_frac))
        err_bad_input(pargs[i]);
    return m;
}

/* a rate covering span (a volume, 0-63) in t ticks; at once for 0 */
static uint16_t rate(uint8_t span, uint16_t t)
{
    if (t == 0)
        return VOICE_NOW;
    uint16_t r = (uint16_t)(((uint16_t)span << 8) / t);
    return r ? r : 1;
}

/* start a note on voice v, of input i's pitch: ticks long (0: held) */
static void start(uint8_t v, uint8_t i, uint16_t ticks)
{
    arg_pitch(i);
    if (v >= VOICES) {
        uint8_t m = fm_note(i);
        fmv_start((uint8_t)(v - VOICES), m, pt_frac, ticks);
        return;
    }
    uint16_t freq = psg_word();
    uint8_t peak = vs_vol[v];
    /* sustain * peak / 63, about (one short, rarely), without a divide (an 8-bit divide
       pulls a runtime routine into resident RAM): x/63 = (x + x/64)/64 */
    uint16_t x = (uint16_t)vs_sus[v] * peak;
    uint8_t sus = (uint8_t)((x + (x >> 6) + 32) >> 6);
    voice_start(v, freq, ticks, peak, sus, rate(peak, vs_att[v]),
                rate((uint8_t)(peak - sus), vs_dec[v]),
                rate(peak, vs_rel[v]));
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
    else
        vs_vol[v] = n;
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
    return NOVALUE;
}

obj p_note(void)
{
    uint8_t v = arg_voice(0);
    arg_pitch(1);   /* its mistakes first, even for a length of 0 */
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

obj p_dotvoicelevel(void) { return mkfix(voice_level(arg_psg(0))); }

obj p_setinstrument(void)
{
    uint8_t v = arg_voice(0);
    if (v < VOICES)
        err_bad_input(pargs[0]);
    fmv_instrument((uint8_t)(v - VOICES), (uint8_t)arg_range(1, 0, FM_PATCHES - 1));
    return NOVALUE;
}
