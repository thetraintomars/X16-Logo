/* sys7.c — the Forth prototype's seventh system bank: the X16's sound
   words, f_x16's numbers from X7_FIRST to X8_FIRST (fsys.h), over
   x16-kit/psg (the same code X16 Logo plays with; its settings here,
   psg_config.h, put it in this bank too). The FM words are sys8.c's, in
   bank 8 with x16-kit/fm; the words here that take any voice hand an FM
   voice's to bank 8 (sys8_far), and QUIET and SOUND? ask it too. With
   Logo's names and voice numbers, the words of both banks:

     TONE ( hz ticks -- )        a square wave on voice 16, waiting
     BGTONE ( hz ticks -- )      queued on voice 15 (hz 0: a rest)
     PLAY ( c-addr u -- )        X16 BASIC FMPLAY notation on voice 24,
                                 waiting; BGPLAY the same queued on 23
     INSTRUMENT ( n -- )         PLAY's and BGPLAY's ROM instrument
     QUIET ( -- ), SOUND? ( -- flag )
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
   f_x16, the interpreter through main.c's sys7_far and sys8_far. */
#pragma clang section text = ".bank7.text" rodata = ".bank7.rodata"

#include <cx16.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"
#include "psg.h"

#define TONE_VOICE 15   /* Logo's voice 16 */

/* each PSG voice's settings, from which its envelope is worked out
   (as Logo's prims/voices.c) */
#define V16(x) {x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x}
static uint8_t vs_wave[VOICES], vs_width[VOICES] = V16(63), vs_vol[VOICES] = V16(63),
    vs_sus[VOICES] = V16(63);
static uint16_t vs_att[VOICES], vs_dec[VOICES], vs_rel[VOICES];

#define MIDI_PITCH 0x8000 /* a pitch cell with this bit: a MIDI note */

/* PSG frequency words of C8 .. B8; lower octaves halve them. Named into
   this bank: sys8.c has the same table, and LTO merges equal constants,
   which put one copy in bank 8 for both (read here as bank 7's bytes) */
static const uint16_t oct8[12] __attribute__((section(".bank7.rodata.oct8"))) = {11237, 11905, 12613, 13363, 14157, 14999,
                                  15891, 16836, 17837, 18898, 20022, 21212};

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

static uint8_t pop_psg(void) { return (uint8_t)(pop_in(1, VOICES) - 1); }

/* the voice n cells down the stack (0: the top), 1-24 */
static uint16_t voice_at(uint8_t n)
{
    uint8_t x = (uint8_t)(f_dsp + 2 * n);
    uint16_t v;
    if (x > DSP0 - 2)
        f_abort(ERR_DSUNDER);
    v = *(uint16_t *)(uintptr_t)x;
    if (v < 1 || v > 24)
        f_abort(ERR_RANGE);
    return v;
}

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
    voice_shape(v, peak, sus, rate(peak, vs_att[v]), rate((uint8_t)(peak - sus), vs_dec[v]),
                rate(peak, vs_rel[v]));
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

/* the words for any voice: an FM voice's (17-24) are bank 8's, which
   has the same numbers (sys8.c) */
#define FM_VOICE(n) (voice_at(n) > VOICES)

BANKED_ENTRY void sys_dispatch7(uint8_t id)
{
    uint16_t a, b;
    uint8_t v;
    switch (id) {
    case X_NOTE:
    case X_VOICEQ:
    case X_VOICELEVEL:
    case X_NOTEOFF:
        if (FM_VOICE(id == X_NOTE ? 2 : 0))
            goto fm;
        break;
    case X_NOTEON:
    case X_SETVOLUME:
    case X_SETPAN:
        if (FM_VOICE(1))
            goto fm;
        break;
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
    case X_QUIET:
        psg_bg_quiet();
        psgv_quiet();
        goto fm; /* and FM's */
    case X_SOUNDQ:
        sys8_far(X_SOUNDQ); /* FM's flag, then the PSG's with it */
        a = pop();
        push(a || snd_bg_busy() || psgv_any() ? 0xFFFF : 0);
        break;
    case X_NOTE: /* ( voice pitch ticks -- ) */
        b = pop();
        a = psg_word(pop()); /* the pitch's mistakes first, even for 0 */
        v = pop_psg();
        if (b)
            voice_start(v, a, b);
        break;
    case X_NOTEON: /* ( voice pitch -- ) */
        a = psg_word(pop());
        voice_start(pop_psg(), a, 0);
        break;
    case X_NOTEOFF: /* ( voice -- ) */
        voice_release(pop_psg());
        break;
    case X_VOICEQ: /* ( voice -- flag ) */
        push(voice_busy(pop_psg()) ? 0xFFFF : 0);
        break;
    case X_VOICELEVEL: /* ( voice -- n ) */
        push(voice_level(pop_psg()));
        break;
    case X_MIDI: /* ( n -- pitch ) */
        push(MIDI_PITCH | pop_in(0, 127));
        break;
    case X_SETWAVE: { /* ( voice wave -- ) */
        static const uint8_t waves[4] = {VOICE_PULSE, VOICE_TRIANGLE, VOICE_SAW, VOICE_NOISE};
        a = pop_in(0, 3);
        v = pop_psg();
        vs_wave[v] = waves[a];
        voice_wave(v, vs_wave[v], vs_width[v]);
        break;
    }
    case X_SETPULSE: /* ( voice width -- ) */
        a = pop_in(0, 63);
        v = pop_psg();
        vs_width[v] = (uint8_t)a;
        voice_wave(v, vs_wave[v], vs_width[v]);
        break;
    case X_SETVOLUME: /* ( voice volume -- ) */
        a = pop_in(0, 63);
        v = pop_psg();
        vs_vol[v] = (uint8_t)a;
        shape(v);
        break;
    case X_SETPAN: /* ( voice side -- ) */
        a = (uint16_t)(pop_in(1, 3) << 6); /* VOICE_LEFT, VOICE_RIGHT */
        voice_pan(pop_psg(), (uint8_t)a);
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
    case X_SOUNDSUM: { /* ( -- ud ) */
        uint32_t s = snd_checksum();
        push((uint16_t)s);
        push((uint16_t)(s >> 16));
        break;
    }
    }
    return;
fm:
    sys8_far(id);
}
