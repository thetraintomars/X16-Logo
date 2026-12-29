/* sys8.c — the Forth prototype's sound words, in bank 8 (forth.h
   SYS8_BANK): f_x16's numbers from X8_FIRST to X9_FIRST (fsys.h), with
   Logo's names and voice numbers, over x16-kit/psg and x16-kit/fm (the
   same code X16 Logo plays with). Their tones, queues and PLAY's ROM
   bridge are here with them (psg_config.h, fm_config.h); the voices are
   bank 7's (VOICE_BANK, with song's drum kit), reached through main.c's
   b7_ FAR stubs. The song words are sys9.c's.

     TONE ( hz ticks -- )        a square wave on voice 16, waiting
     BGTONE ( hz ticks -- )      queued on voice 15 (hz 0: a rest)
     PLAY ( c-addr u -- )        X16 BASIC FMPLAY notation on voice 24,
                                 waiting; BGPLAY the same queued on 23
     INSTRUMENT ( n -- )         PLAY's and BGPLAY's ROM instrument
     QUIET ( -- ), SOUND? ( -- flag )  (songs too)
     NOTE ( voice pitch ticks -- ), NOTEON ( voice pitch -- ),
     NOTEOFF ( voice -- ), VOICE? ( voice -- flag ),
     VOICE-LEVEL ( voice -- n )  (Logo's .VOICELEVEL)
     MIDI ( n -- pitch )         a MIDI note number as a pitch
     SETWAVE ( voice wave -- )   0 square, 1 triangle, 2 saw, 3 noise
     SETPULSE SETVOLUME ( voice n -- ), SETPAN ( voice side -- ) with
                                 1 left, 2 right, 3 both
     SETENVELOPE ( voice attack decay sustain release -- )
     SETINSTRUMENT ( voice n -- ), SETPATCH ( voice c-addr -- ): 26
                                 bytes in the ROM's patch format
     SETWOBBLE ( speed wave -- ) wave 0 saw, 1 square, 2 triangle,
                                 3 random; SETVIBRATO SETTREMOLO
                                 ( voice depth -- )
     SOUND-CHECKSUM ( -- ud )    for tests (0 outside the test build)

   Voices 1-16 are the PSG, 17-24 FM. A pitch is a number of hertz
   (1-24411), as in Logo, or MIDI's (60 middle C, 69 the A of 440 Hz),
   which is exact on every voice. Compiled code reaches these through
   f_x16, the interpreter through main.c's sys8_far. */
#pragma clang section text = ".bank8.text" rodata = ".bank8.rodata"

#include <cx16.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "fm.h"
#include "forth.h"
#include "fsys.h"
#include "psg.h"
#include "song.h"

#define TONE_VOICE 15     /* Logo's voice 16 */
#define PLAY_CHANNEL 7    /* FM channel 7: Logo's voice 24 */
#define MIDI_PITCH 0x8000 /* a pitch cell with this bit: a MIDI note */

uint8_t fm_chosen; /* INSTRUMENT (or the piano) loaded for PLAY (resident) */

/* each PSG voice's settings, from which its envelope is worked out
   (as Logo's prims/voices.c); resident, as all sys*.c data */
#define V16(x) {x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x}
/* (in this bank's data, not resident RAM: only this file uses them) */
#define BANK8_DATA __attribute__((section(".bank8.data.vs")))
static uint8_t vs_wave[VOICES] BANK8_DATA, vs_width[VOICES] BANK8_DATA = V16(63),
                                vs_vol[VOICES] BANK8_DATA = V16(63), vs_sus[VOICES] BANK8_DATA = V16(63);
static uint16_t vs_att[VOICES] BANK8_DATA, vs_dec[VOICES] BANK8_DATA, vs_rel[VOICES] BANK8_DATA;

/* PSG frequency words of C8 .. B8; lower octaves halve them. Named into
   this bank: sys9.c has the same table, and LTO merges equal constants
   (which put one copy in another bank for both, 2026-12-28) */
static const uint16_t oct8[12] __attribute__((section(".bank8.rodata.oct8"))) = {
    11237, 11905, 12613, 13363, 14157, 14999, 15891, 16836, 17837, 18898, 20022, 21212};

/* a 16-bit divide by shifts (one of llvm-mos's would go resident) */
static uint16_t div16(uint16_t n, uint16_t d)
{
    uint16_t q = 0, r = 0;
    uint8_t k;
    for (k = 0; k < 16; k++) {
        r = (uint16_t)(r << 1 | n >> 15);
        n = (uint16_t)(n << 1);
        q = (uint16_t)(q << 1);
        if (r >= d) {
            r = (uint16_t)(r - d);
            q |= 1;
        }
    }
    return q;
}

/* the top of the stack, lo..hi, else the range error */
static uint16_t pop_in(uint16_t lo, uint16_t hi)
{
    uint16_t v = pop();
    if (v < lo || v > hi)
        f_abort(ERR_RANGE);
    return v;
}

static uint8_t pop_voice(void) { return (uint8_t)(pop_in(1, VOICES + FM_VOICES) - 1); }

static uint8_t pop_psg(void) { return (uint8_t)(pop_in(1, VOICES) - 1); }

static uint8_t pop_fm(void) { return (uint8_t)(pop_in(VOICES + 1, VOICES + FM_VOICES) - VOICES - 1); }

/* a MIDI note's semitone (0-11) and octave (-1..9), without a divide */
static uint8_t semi_of(uint8_t m, int8_t *o)
{
    int8_t oc = -1;
    while (m >= 12) {
        m = (uint8_t)(m - 12);
        ++oc;
    }
    *o = oc;
    return m;
}

/* pitch cell p as a PSG frequency word */
static uint16_t psg_word(uint16_t p)
{
    if (p & MIDI_PITCH) {
        int8_t o;
        uint8_t s = semi_of((uint8_t)p, &o);
        if (o < 0 || o > 8)
            f_abort(ERR_RANGE);
        uint8_t sh = (uint8_t)(8 - o);
        uint16_t f = oct8[s];
        return sh ? (uint16_t)((f + (1u << (sh - 1))) >> sh) : f;
    }
    if (p < 1 || p > SND_MAX_HZ)
        f_abort(ERR_RANGE);
    return SND_FREQ_WORD(p);
}

/* pitch cell p as an FM voice's MIDI note, and 64ths above it (*frac)
   for a pitch in hertz (as Logo's prims/pitch.inc fm_note) */
static uint8_t fm_note(uint16_t p, uint8_t *frac)
{
    uint8_t m;
    *frac = 0;
    if (p & MIDI_PITCH) {
        m = (uint8_t)p;
    } else {
        if (p < 1 || p > SND_MAX_HZ)
            f_abort(ERR_RANGE);
        /* hz to a frequency word 1024 times over, doubled up into the
           table's octave (8) to find the octave, then the semitone and
           the fraction between it and the next */
        uint32_t f = (uint32_t)p * 2749u;
        int8_t o = 8;
        while (f < ((uint32_t)oct8[0] << 10)) {
            f <<= 1;
            if (--o < 0)
                f_abort(ERR_RANGE);
        }
        uint16_t w = (uint16_t)(f >> 10);
        if (w >= 2u * oct8[0])
            f_abort(ERR_RANGE);
        uint8_t s = 11;
        while (w < oct8[s])
            --s;
        uint16_t lo = oct8[s], hi = s == 11 ? 2u * oct8[0] : oct8[s + 1];
        uint16_t fr = div16((uint16_t)((w - lo) << 5), (uint16_t)((hi - lo) >> 1));
        *frac = fr > 63 ? 63 : (uint8_t)fr;
        m = (uint8_t)(12 * (o + 1) + s);
    }
    if (m < FM_MIDI_LO || m > FM_MIDI_HI || (m == FM_MIDI_HI && *frac))
        f_abort(ERR_RANGE);
    return m;
}

/* a rate covering span (a volume, 0-63) in t ticks; at once for 0 */
static uint16_t rate(uint8_t span, uint16_t t)
{
    if (t == 0)
        return VOICE_NOW;
    uint16_t r = div16((uint16_t)span << 8, t);
    return r ? r : 1;
}

/* voice v's envelope from its settings, for its next notes (Logo's
   prims/voices.c shape) */
static void shape(uint8_t v)
{
    uint8_t peak = vs_vol[v];
    /* sustain * peak / 63, about, without a divide: x/63 = (x + x/64)/64 */
    uint16_t x = (uint16_t)vs_sus[v] * peak;
    uint8_t sus = (uint8_t)((x + (x >> 6) + 32) >> 6);
    b7_voice_shape(v, peak, sus, rate(peak, vs_att[v]), rate((uint8_t)(peak - sus), vs_dec[v]),
                   rate(peak, vs_rel[v]));
}

/* a note on voice v (0-23) of pitch p, ticks long (0: held) */
static void start(uint8_t v, uint16_t p, uint16_t ticks)
{
    if (v >= VOICES) {
        uint8_t frac, m = fm_note(p, &frac);
        b7_fmv_start((uint8_t)(v - VOICES), m, frac, ticks);
    } else {
        b7_voice_start(v, psg_word(p), ticks);
    }
}

/* wait t 60ths by the KERNAL's clock */
static void wait_ticks(uint16_t t)
{
    while (t--) {
        uint8_t now = (uint8_t)cx16_k_rdtim();
        while ((uint8_t)cx16_k_rdtim() == now)
            ;
    }
}

static bool room(void)
{
    wait_ticks(1);
    return true;
}

/* PLAY's and BGPLAY's ( c-addr u -- ): the string into fm_text, in
   capitals; its length */
static uint8_t play_text(void)
{
    uint16_t u = pop(), a = pop(), k;
    char *t = fm_text();
    if (u > FM_TEXT_MAX)
        f_abort(ERR_RANGE);
    for (k = 0; k < u; k++) {
        char c = (char)d_peek((uint16_t)(a + k));
        t[k] = c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c;
    }
    if (!fm_chosen) { /* the piano, as Logo's PLAY starts with */
        fm_patch(PLAY_CHANNEL, 0);
        fm_bg_patch(0);
        fm_chosen = 1;
    }
    return (uint8_t)u;
}

void b18_edit_word(uint8_t id); /* edit18.c, in bank 18 (main.c's stub) */

BANKED_ENTRY void sys_dispatch8(uint8_t id)
{
    uint16_t a, b;
    uint8_t v;
    if (id >= X_EDITOPEN) {
        b18_edit_word(id); /* EDIT's words */
        return;
    }
    switch (id) {
    case X_TONE: /* ( hz ticks -- ) */
        b = pop();
        a = pop();
        if ((int16_t)a <= 0 || (int16_t)b <= 0)
            break;
        snd_tone(TONE_VOICE, a > SND_MAX_HZ ? SND_MAX_HZ : a, SND_VOLUME);
        wait_ticks(b);
        snd_off(TONE_VOICE);
        break;
    case X_BGTONE: /* ( hz ticks -- ) */
        b = pop();
        a = pop_in(0, SND_MAX_HZ);
        if (b)
            while (!snd_bg_add(a, b))
                wait_ticks(1); /* the queue is full: wait for room */
        break;
    case X_QUIET: /* every sound, and the song (as Logo's QUIET) */
        __asm__ volatile("sei" ::: "memory");
        sg_on = 0;
        mb_n = 0;
        sg_fade = 0;
        __asm__ volatile("cli" ::: "memory");
        b7_fmv_quiet();
        b7_psgv_quiet();
        fm_bg_quiet();
        psg_bg_quiet();
        break;
    case X_SOUNDQ:
        push(snd_bg_busy() || fm_bg_busy() || sg_on || b7_psgv_any() || b7_fmv_any() ? 0xFFFF : 0);
        break;
    case X_PLAY: { /* ( c-addr u -- ) */
        uint8_t n = play_text();
        if (n)
            fm_play_text(PLAY_CHANNEL, n);
        break;
    }
    case X_BGPLAY: /* ( c-addr u -- ) */
        fm_bg_text(fm_text(), play_text(), room);
        break;
    case X_INSTRUMENT: /* ( n -- ) */
        a = pop_in(0, FM_PATCHES - 1);
        /* as a voice's (Logo's INSTRUMENT): the channel's pan, volume
           and wobble kept, not the instrument's */
        b7_fmv_instrument(PLAY_CHANNEL, (uint8_t)a);
        b7_fmv_instrument(FM_BG_CHANNEL, (uint8_t)a);
        fm_chosen = 1;
        break;
    case X_NOTE: /* ( voice pitch ticks -- ) */
        b = pop();
        a = pop();
        v = pop_voice();
        if (v >= VOICES) { /* the pitch's mistakes first, even for 0 */
            uint8_t f;
            fm_note(a, &f);
        } else {
            psg_word(a);
        }
        if (b)
            start(v, a, b);
        break;
    case X_NOTEON: /* ( voice pitch -- ) */
        a = pop();
        start(pop_voice(), a, 0);
        break;
    case X_NOTEOFF: /* ( voice -- ) */
        v = pop_voice();
        if (v >= VOICES)
            b7_fmv_release((uint8_t)(v - VOICES));
        else
            b7_voice_release(v);
        break;
    case X_VOICEQ: /* ( voice -- flag ) */
        v = pop_voice();
        push((v >= VOICES ? b7_fmv_busy((uint8_t)(v - VOICES)) : b7_voice_busy(v)) ? 0xFFFF : 0);
        break;
    case X_VOICELEVEL: /* ( voice -- n ) */
        v = pop_voice();
        push(v < VOICES ? b7_voice_level(v) : b7_fmv_level((uint8_t)(v - VOICES)));
        break;
    case X_MIDI: /* ( n -- pitch ) */
        push(MIDI_PITCH | pop_in(0, 127));
        break;
    case X_SETWAVE: { /* ( voice wave -- ) */
        static const uint8_t waves[4] = {VOICE_PULSE, VOICE_TRIANGLE, VOICE_SAW, VOICE_NOISE};
        a = pop_in(0, 3);
        v = pop_psg();
        vs_wave[v] = waves[a];
        b7_voice_wave(v, vs_wave[v], vs_width[v]);
        break;
    }
    case X_SETPULSE: /* ( voice width -- ) */
        a = pop_in(0, 63);
        v = pop_psg();
        vs_width[v] = (uint8_t)a;
        b7_voice_wave(v, vs_wave[v], vs_width[v]);
        break;
    case X_SETVOLUME: /* ( voice volume -- ) */
        a = pop_in(0, 63);
        v = pop_voice();
        if (v >= VOICES) {
            b7_fmv_volume((uint8_t)(v - VOICES), (uint8_t)a);
        } else {
            vs_vol[v] = (uint8_t)a;
            shape(v);
        }
        break;
    case X_SETPAN: /* ( voice side -- ) */
        a = (uint16_t)(pop_in(1, 3) << 6); /* VOICE_LEFT, VOICE_RIGHT */
        v = pop_voice();
        if (v >= VOICES)
            b7_fmv_pan((uint8_t)(v - VOICES), (uint8_t)a);
        else
            b7_voice_pan(v, (uint8_t)a);
        break;
    case X_SETENVELOPE: { /* ( voice attack decay sustain release -- ) */
        uint16_t r = pop_in(0, 32767), s = pop_in(0, 63), d = pop_in(0, 32767);
        a = pop_in(0, 32767);
        v = pop_psg();
        vs_att[v] = a;
        vs_dec[v] = d;
        vs_sus[v] = (uint8_t)s;
        vs_rel[v] = r;
        shape(v);
        break;
    }
    case X_SETINSTRUMENT: /* ( voice n -- ) */
        a = pop_in(0, FM_PATCHES - 1);
        b7_fmv_instrument(pop_fm(), (uint8_t)a);
        break;
    case X_SETPATCH: { /* ( voice c-addr -- ): into bank 7's fmv_own */
        uint8_t k;
        a = pop();
        v = pop_fm();
        for (k = 0; k < FM_PATCH_BYTES; k++)
            cb_poke(VOICE_BANK, (uint16_t)(uintptr_t)&fmv_own[k], d_peek((uint16_t)(a + k)));
        b7_fmv_own_load(v);
        break;
    }
    case X_SETWOBBLE: /* ( speed wave -- ) */
        b = pop_in(0, 3);
        a = pop_in(0, 52);
        b7_fmv_lfo(FMV_WOBBLE, (uint8_t)a, (uint8_t)b);
        break;
    case X_SETVIBRATO: /* ( voice depth -- ) */
        a = pop_in(0, 7);
        b7_fmv_lfo(FMV_VIBRATO, pop_fm(), (uint8_t)a);
        break;
    case X_SETTREMOLO: /* ( voice depth -- ) */
        a = pop_in(0, 3);
        b7_fmv_lfo(FMV_TREMOLO, pop_fm(), (uint8_t)a);
        break;
    case X_SOUNDSUM: { /* ( -- ud ) */
        uint32_t s = snd_checksum();
        push((uint16_t)s);
        push((uint16_t)(s >> 16));
        break;
    }
    }
}
