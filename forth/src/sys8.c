/* sys8.c — the Forth prototype's FM sound words, in bank 8 with
   x16-kit/fm (fm_config.h puts it here; the bank's other code is
   x16-kit/gfx's 640x480): f_x16's numbers from X8_FIRST (fsys.h), and
   the FM half of bank 7's words for any voice (sys7.c has the list),
   which it hands here with their numbers, the voice 17-24. Compiled
   code reaches these through f_x16, the interpreter and bank 7 through
   main.c's sys8_far. */
#pragma clang section text = ".bank8.text" rodata = ".bank8.rodata"

#include <cx16.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "fm.h"
#include "forth.h"
#include "fsys.h"

#define VOICES 16       /* the PSG's, before the FM voices */
#define PLAY_CHANNEL 7  /* FM channel 7: Logo's voice 24 */
#define MIDI_PITCH 0x8000 /* a pitch cell with this bit: a MIDI note (sys7.c MIDI) */
#define SND_MAX_HZ 24411  /* x16-kit/psg's highest */

static uint8_t chosen; /* INSTRUMENT (or the piano) loaded for PLAY */

/* PSG frequency words of C8 .. B8 (sys7.c's), for a pitch in hertz;
   named into this bank, as LTO merges equal constants (sys7.c) */
static const uint16_t oct8[12] __attribute__((section(".bank8.rodata.oct8"))) = {11237, 11905, 12613, 13363, 14157, 14999,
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

/* an FM voice, 17-24, as its channel */
static uint8_t pop_fm(void) { return (uint8_t)(pop_in(VOICES + 1, VOICES + FM_VOICES) - VOICES - 1); }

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
    if (!chosen) { /* the piano, as Logo's PLAY starts with */
        fm_patch(PLAY_CHANNEL, 0);
        fm_bg_patch(0);
        chosen = 1;
    }
    return (uint8_t)u;
}

BANKED_ENTRY void sys_dispatch8(uint8_t id)
{
    uint16_t a, b;
    uint8_t ch;
    switch (id) {
    /* ---- the FM half of bank 7's words ---- */
    case X_QUIET:
        fm_bg_quiet();
        fmv_quiet();
        break;
    case X_SOUNDQ: /* ( -- flag ): FM's part */
        push(fm_bg_busy() || fmv_any() ? 0xFFFF : 0);
        break;
    case X_NOTE: { /* ( voice pitch ticks -- ) */
        uint8_t frac, m;
        b = pop();
        m = fm_note(pop(), &frac); /* the pitch's mistakes first, even for 0 */
        ch = pop_fm();
        if (b)
            fmv_start(ch, m, frac, b);
        break;
    }
    case X_NOTEON: { /* ( voice pitch -- ) */
        uint8_t frac, m = fm_note(pop(), &frac);
        fmv_start(pop_fm(), m, frac, 0);
        break;
    }
    case X_NOTEOFF:
        fmv_release(pop_fm());
        break;
    case X_VOICEQ:
        push(fmv_busy(pop_fm()) ? 0xFFFF : 0);
        break;
    case X_VOICELEVEL:
        push(fmv_level(pop_fm()));
        break;
    case X_SETVOLUME: /* ( voice volume -- ) */
        a = pop_in(0, 63);
        fmv_volume(pop_fm(), (uint8_t)a);
        break;
    case X_SETPAN: /* ( voice side -- ) */
        a = (uint16_t)(pop_in(1, 3) << 6); /* VOICE_LEFT, VOICE_RIGHT */
        fmv_pan(pop_fm(), (uint8_t)a);
        break;
    /* ---- FM's own ---- */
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
        fmv_instrument(PLAY_CHANNEL, (uint8_t)a);
        fmv_instrument(FM_BG_CHANNEL, (uint8_t)a);
        chosen = 1;
        break;
    case X_SETINSTRUMENT: /* ( voice n -- ) */
        a = pop_in(0, FM_PATCHES - 1);
        fmv_instrument(pop_fm(), (uint8_t)a);
        break;
    case X_SETPATCH: { /* ( voice c-addr -- ) */
        uint8_t k;
        a = pop();
        ch = pop_fm();
        for (k = 0; k < FM_PATCH_BYTES; k++)
            fmv_own[k] = d_peek((uint16_t)(a + k));
        fmv_own_load(ch);
        break;
    }
    case X_SETWOBBLE: /* ( speed wave -- ) */
        b = pop_in(0, 3);
        a = pop_in(0, 52);
        fmv_lfo(FMV_WOBBLE, (uint8_t)a, (uint8_t)b);
        break;
    case X_SETVIBRATO: /* ( voice depth -- ) */
        a = pop_in(0, 7);
        fmv_lfo(FMV_VIBRATO, pop_fm(), (uint8_t)a);
        break;
    case X_SETTREMOLO: /* ( voice depth -- ) */
        a = pop_in(0, 3);
        fmv_lfo(FMV_TREMOLO, pop_fm(), (uint8_t)a);
        break;
    }
}
