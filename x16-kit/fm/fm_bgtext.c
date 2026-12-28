/* fm_bgtext.c — PLAY's notation (X16 BASIC's FMPLAY) turned into the
   queue's notes, for a note string played in the background: fm_bg_text
   (fm.h). FM_BANK on the X16 if defined (fm_place.h); the same on a PC.
   Part of x16-kit (MIT licence; see README.md). From X16 Logo's
   prims/sound.c (BGPLAY).

   The ROM's player can't run from the interrupt, so this reads the
   notes itself: A-G (with + and - for sharps and flats, a length 1-64,
   dots), R (a rest), O (octave 0-7), L (the default length), T (tempo
   1-255, quarter notes a minute), > and <. Anything else is skipped.
   Octave, length and tempo carry on from one string to the next, as the
   ROM's do. */
#include "fm_place.h"
#if defined(__mos__) && defined(FM_BANK)
FM_PLACE(FM_BANK)
#define BDATA FM_DATA(FM_BANK)
#else
#define BDATA
#endif

#include "fm.h"

static BDATA uint8_t bp_oct = 4, bp_len = 4, bp_tempo = 120;

/* the number at t[*i] (digits), or -1 if there is none */
static int16_t bp_num(const char *t, uint16_t *i, uint16_t len)
{
    int16_t n = -1;
    while (*i < len && t[*i] >= '0' && t[*i] <= '9') {
        n = (int16_t)((n < 0 ? 0 : n) * 10 + (t[*i] - '0'));
        if (n > 999)
            n = 999;
        ++*i;
    }
    return n;
}

/* a 16-bit divide by shifts (llvm-mos's would pull a runtime routine
   into resident RAM), unless the program has its own: FM_UDIV16 */
#if defined(FM_UDIV16)
#define div16 FM_UDIV16
#else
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
#endif

bool fm_bg_text(const char *t, uint16_t len, bool (*room)(void))
{
    uint16_t i = 0;
    /* semitones above C for A..G; YM2151 note codes for C#..B (C is
       code 14 of the octave below) */
    static const uint8_t semi[7] = {9, 11, 0, 2, 4, 5, 7};
    static const uint8_t code[12] = {14, 0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13};
    while (i < len) {
        char c = t[i++];
        int16_t n;
        if ((c >= 'A' && c <= 'G') || c == 'R') {
            int16_t s = c == 'R' ? 0 : semi[c - 'A'];
            while (i < len && (t[i] == '+' || t[i] == '-'))
                s += t[i++] == '+' ? 1 : -1;
            n = bp_num(t, &i, len);
            uint8_t l = n >= 1 && n <= 64 ? (uint8_t)n : bp_len;
            /* length in half ticks: a whole note is 4 quarters of
               3600/tempo ticks; each dot adds half of what it adds last */
            uint16_t half = div16(28800u, (uint16_t)(bp_tempo * l)); /* <= 28800 */
            uint16_t h2 = half;
            while (i < len && t[i] == '.') {
                half /= 2;
                h2 += half; /* < 2 * 28800 */
                ++i;
            }
            uint16_t ticks = (uint16_t)((h2 + 1) / 2);
            if (ticks == 0)
                ticks = 1;
            uint8_t kc = FM_REST;
            if (c != 'R') {
                /* octave and semitone without dividing: the letter's
                   semitone plus sharps and flats, folded once each way */
                int8_t o = (int8_t)bp_oct;
                if (s >= 12) {
                    s -= 12;
                    ++o;
                }
                if (s < 0) {
                    s += 12;
                    --o;
                }
                if (s < 0 || s > 11)
                    s = s < 0 ? 0 : 11; /* a dozen sharps: give up */
                if (o > 7) {
                    o = 7;
                    s = 11;
                }
                if (o < 0 || (o == 0 && s == 0)) {
                    o = 0;
                    s = 1; /* C0 has no key code: C#0 */
                }
                kc = s ? (uint8_t)(o << 4 | code[s]) : (uint8_t)((o - 1) << 4 | 14);
            }
            while (!fm_bg_add(kc, ticks))
                if (!room()) /* full: the program waits, or gives up */
                    return false;
        } else if (c == 'O') {
            n = bp_num(t, &i, len);
            if (n >= 0 && n <= 7)
                bp_oct = (uint8_t)n;
        } else if (c == 'L') {
            n = bp_num(t, &i, len);
            if (n >= 1 && n <= 64)
                bp_len = (uint8_t)n;
        } else if (c == 'T') {
            n = bp_num(t, &i, len);
            if (n >= 1 && n <= 255)
                bp_tempo = (uint8_t)n;
        } else if (c == '>') {
            if (bp_oct < 7)
                ++bp_oct;
        } else if (c == '<') {
            if (bp_oct > 0)
                --bp_oct;
        }
    }
    return true;
}
