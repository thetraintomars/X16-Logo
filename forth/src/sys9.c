/* sys9.c — the Forth prototype's song words, in bank 9 (forth.h
   SYS9_BANK) with x16-kit/song's drums' names; its player and pattern
   store are bank 10's (song_config.h), reached through main.c's b10_
   FAR stubs: f_x16's numbers from X9_FIRST (fsys.h). Logo's names
   and notation (Tim, 2026-12-28: parsing words), the inputs on the
   stack otherwise:

     PATTERN name                 begin a pattern (or one replacing it)
     voice TRACK: steps ...       a track, its steps the rest of the line
     KIT TRACK: steps ...         the drum kit's track (KIT is 25)
     END-PATTERN                  store it
     PLAYSONG LOOPSONG ( c-addr u -- )  the patterns named in the
                                  string, once or over and over
     STOPSONG, SONG? ( -- flag ), SETTEMPO ( bpm -- ), FADE ( ticks -- ),
     MUTE UNMUTE ( voice -- ) (KIT too), NEXTPATTERN,
     CURRENTPATTERN ( -- c-addr u ), BEATNUMBER ( -- n ),
     ERASEPATTERN name, ERASEPATTERNS
     DRUM name ( -- n )           a drum's number (25-87)
     SETDRUM ( drum voice pitch -- )  the drum played on that voice
                                  (voice 0: the ROM's FM drum again)

   A step is a quarter of a beat: a pitch (a note name such as c4, f+3 or
   b-5, sharps + or #, flats -, octave 0-8, 4 if left out; or hertz), -
   to hold the note, . to let it go; then /volume (0-63) for a softer
   note, as c4/40. A kit step is a drum's name (kick snare hat ...,
   x16-kit/song's song_drum), several joined by +, as kick+hat, or - or
   .; /volume too. Every track of a pattern has as many steps as the
   first. The tracks are read into data space above HERE (not taken:
   nothing else may use it until END-PATTERN), then handed to the kit.
   Compiled code reaches these through f_x16, the interpreter through
   main.c's sys9_far. */
#pragma clang section text = ".bank9.text" rodata = ".bank9.rodata"

#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"
#include "song.h"

#define VOICES 16         /* the PSG's, before the FM voices */
#define KIT_VOICE 25      /* KIT: SONG_KIT_V + 1, as the voices count from 1 */
#define MIDI_PITCH 0x8000 /* a pitch cell with this bit: a MIDI note (sys8.c) */
#define SND_MAX_HZ 24411
#define FM_MIDI_LO 13
#define FM_MIDI_HI 108

/* the pattern being read (resident, as all sys*.c data): its name, and
   the tracks in data space from pt_at to pt_end: each a voice (0-24),
   its tracks (a kit's: as many as a step's drums, at most), then its
   steps: 3 bytes (lo, hi, d), or a kit's: its drums' count, the drums,
   then d */
static uint8_t pt_on, pt_n, pt_tracks, pt_ntr, pt_steps, pt_wide, pt_need[8];
static char pt_name[SONG_NAME + 1];
static uint16_t pt_at, pt_end, pt_w; /* pt_w: where a track is being written */
static char cur_name[SONG_NAME + 1]; /* CURRENTPATTERN's */

/* PSG frequency words of C8 .. B8; lower octaves halve them. Named into
   this bank: sys8.c has the same table, and LTO merges equal constants */
static const uint16_t oct8[12] __attribute__((section(".bank9.rodata.oct8"))) = {
    11237, 11905, 12613, 13363, 14157, 14999, 15891, 16836, 17837, 18898, 20022, 21212};

static __attribute__((noreturn)) void mistake(void) { f_abort(ERR_SONG); }

/* the top of the stack, lo..hi, else the range error */
static uint16_t pop_in(uint16_t lo, uint16_t hi)
{
    uint16_t v = pop();
    if (v < lo || v > hi)
        f_abort(ERR_RANGE);
    return v;
}

/* the next blank-delimited name on the line, 0 at its end; lower case
   in buf (at most SONG_NAME + 1 characters: a longer one is a mistake) */
static uint8_t token(char *buf, const char **at)
{
    uint8_t n = 0;
    while (tin < tlen && (uint8_t)tib[tin] <= ' ')
        tin++;
    *at = &tib[tin];
    while (tin < tlen && (uint8_t)tib[tin] > ' ') {
        char c = tib[tin++];
        if (n < SONG_NAME + 1)
            buf[n] = c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
        n++;
    }
    if (tin < tlen)
        tin++;
    return n;
}

/* a whole number of digits, or -1 */
static int32_t digits(const char *s, uint8_t n)
{
    int32_t v = 0;
    if (!n)
        return -1;
    for (uint8_t k = 0; k < n; k++) {
        if (s[k] < '0' || s[k] > '9' || v > 100000)
            return -1;
        v = v * 10 + (s[k] - '0');
    }
    return v;
}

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

/* A pitch: Hz (pt_hz), or a semitone (pt_s, above C) in an octave
   (pt_o); pt_frac 64ths above it for Hz on an FM voice */
static uint16_t pt_hz;
static uint8_t pt_s, pt_frac;
static int8_t pt_o;

/* a note name (pt_s, pt_o), as Logo's prims/pitch.inc reads one */
static bool note_name(const char *t, uint8_t n)
{
    /* (named into this bank, as oct8: x16-kit/fm's fm_bgtext.c has the same) */
    static const uint8_t semi[7] __attribute__((section(".bank9.rodata.semi"))) = {9, 11, 0, 2, 4, 5, 7};
    if (!n || t[0] < 'a' || t[0] > 'g')
        return false;
    int8_t s = (int8_t)semi[t[0] - 'a'], o = 4;
    uint8_t k = 1;
    for (; k < n && (t[k] == '+' || t[k] == '#' || t[k] == '-'); ++k)
        s = (int8_t)(s + (t[k] == '-' ? -1 : 1));
    if (k < n) {
        if (k + 1 != n || t[k] < '0' || t[k] > '8')
            return false;
        o = (int8_t)(t[k] - '0');
    }
    if (s >= 12) { /* folded once each way */
        s = (int8_t)(s - 12);
        ++o;
    }
    if (s < 0) {
        s = (int8_t)(s + 12);
        --o;
    }
    if (s < 0 || s >= 12 || o < 0 || o > 8)
        return false;
    pt_hz = 0;
    pt_s = (uint8_t)s;
    pt_o = o;
    return true;
}

/* a pitch cell (sys8.c's: Hz, or MIDI_PITCH | a MIDI note) as pt_* */
static void pitch_cell(uint16_t p)
{
    if (p & MIDI_PITCH) {
        uint8_t m = (uint8_t)p;
        int8_t o = -1;
        if (m > 127)
            f_abort(ERR_RANGE);
        while (m >= 12) {
            m = (uint8_t)(m - 12);
            ++o;
        }
        if (o < 0 || o > 8)
            f_abort(ERR_RANGE);
        pt_hz = 0;
        pt_s = m;
        pt_o = o;
    } else {
        if (p < 1 || p > SND_MAX_HZ)
            f_abort(ERR_RANGE);
        pt_hz = p;
    }
}

/* the pitch as a step for voice v (0-23): a PSG frequency word, or an
   FM key code and key fraction register + 1; false if out of range */
static bool pitch_step(uint8_t v, uint8_t *lo, uint8_t *hi)
{
    if (v < VOICES) {
        uint16_t w;
        if (pt_hz) {
            w = (uint16_t)(((uint32_t)pt_hz * 2749u) >> 10);
        } else {
            uint8_t sh = (uint8_t)(8 - pt_o);
            uint16_t f = oct8[pt_s];
            w = sh ? (uint16_t)((f + (1u << (sh - 1))) >> sh) : f;
        }
        *lo = (uint8_t)w;
        *hi = (uint8_t)(w >> 8);
        return true;
    }
    pt_frac = 0;
    if (pt_hz) { /* Logo's fm_note: the octave, semitone and fraction */
        uint32_t f = (uint32_t)pt_hz * 2749u;
        int8_t o = 8;
        while (f < ((uint32_t)oct8[0] << 10)) {
            f <<= 1;
            if (--o < 0)
                return false;
        }
        uint16_t w = (uint16_t)(f >> 10);
        if (w >= 2u * oct8[0])
            return false;
        uint8_t s = 11;
        while (w < oct8[s])
            --s;
        uint16_t l = oct8[s], h = s == 11 ? 2u * oct8[0] : oct8[s + 1];
        uint16_t fr = div16((uint16_t)((w - l) << 5), (uint16_t)((h - l) >> 1));
        pt_frac = fr > 63 ? 63 : (uint8_t)fr;
        pt_s = s;
        pt_o = o;
    }
    uint8_t m = (uint8_t)(12 * (pt_o + 1) + pt_s);
    if (m < FM_MIDI_LO || m > FM_MIDI_HI || (m == FM_MIDI_HI && pt_frac))
        return false;
    /* the YM2151's key code: the octave, then the note's code from C#
       (C is code 14 of the octave below) */
    static const uint8_t code[12] __attribute__((section(".bank9.rodata.code"))) = {
        14, 0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13};
    uint8_t o = (uint8_t)pt_o;
    *lo = pt_s ? (uint8_t)(o << 4 | code[pt_s]) : (uint8_t)((o - 1) << 4 | 14);
    *hi = (uint8_t)(pt_frac << 2 | 1); /* never 0: not a rest */
    return true;
}

/* a byte into the pattern's buffer above HERE (pt_end moves past a
   track only once it has all been read: a mistake leaves it out) */
static void put(uint8_t b)
{
    if (pt_w >= DATA_TOP)
        f_abort(ERR_DATAFULL);
    d_poke(pt_w++, b);
}

/* step text t (n characters): its /volume split off into *d (63 -
   volume, 0 if none); the length left */
static uint8_t volume(const char *t, uint8_t n, uint8_t *d, const char *at, uint8_t len)
{
    uint8_t k = 0;
    *d = 0;
    while (k < n && t[k] != '/')
        k++;
    if (k < n) {
        int32_t v = digits(t + k + 1, (uint8_t)(n - k - 1));
        if (v < 0 || v > 63 || k == 0)
            b1_undefined(at, len);
        *d = (uint8_t)(63 - v);
        pt_wide = 1;
    }
    return k;
}

/* voice TRACK: steps ...: the rest of the line as one track's steps */
static void track(uint16_t voice)
{
    char t[SONG_NAME + 1];
    const char *at;
    uint8_t n, v, lanes = 1, steps = 0, d;
    uint16_t lanes_at;
    if (!pt_on)
        mistake();
    if (voice < 1 || voice > KIT_VOICE)
        f_abort(ERR_RANGE);
    v = (uint8_t)(voice - 1);
    /* one track a voice, one kit, at most SONG_TRACKS in all */
    for (uint16_t p = pt_at; p < pt_end;) {
        uint8_t pv = d_peek(p), k;
        if (pv == v)
            mistake();
        p = (uint16_t)(p + 2);
        for (k = 0; k < pt_steps; k++)
            p = (uint16_t)(p + (pv == SONG_KIT_V ? d_peek(p) + 2 : 3));
    }
    pt_w = pt_end;
    put(v);
    lanes_at = pt_w;
    put(1);
    while ((n = token(t, &at)) != 0) {
        uint8_t len = n;
        if (n > SONG_NAME)
            b1_undefined(at, len);
        n = volume(t, n, &d, at, len);
        if (n == 1 && (t[0] == '-' || t[0] == '.')) {
            if (d)
                b1_undefined(at, len); /* a volume is a note's */
            if (v == SONG_KIT_V) {
                put(0);
                put(0);
            } else {
                put(t[0] == '-' ? 0xFF : 0);
                put(t[0] == '-' ? 0xFF : 0);
                put(0);
            }
        } else if (v == SONG_KIT_V) { /* drums joined by + */
            uint8_t h = 0, k = 0;
            uint16_t c = pt_w;
            put(0);
            while (k < n) {
                uint8_t e = k, g;
                while (e < n && t[e] != '+')
                    e++;
                g = song_drum(t + k, (uint8_t)(e - k));
                if (!g || h == SONG_TRACKS)
                    b1_undefined(at, len);
                put(g);
                pt_need[(g - 25) >> 3] |= (uint8_t)(1u << ((g - 25) & 7));
                h++;
                k = (uint8_t)(e + 1);
            }
            d_poke(c, h);
            put(d);
            if (h > lanes)
                lanes = h;
        } else {
            uint8_t lo, hi;
            int32_t hz = digits(t, n);
            if (hz >= 0) {
                if (hz < 1 || hz > SND_MAX_HZ)
                    b1_undefined(at, len);
                pt_hz = (uint16_t)hz;
            } else if (!note_name(t, n)) {
                b1_undefined(at, len);
            }
            if (!pitch_step(v, &lo, &hi))
                b1_undefined(at, len);
            put(lo);
            put(hi);
            put(d);
        }
        if (++steps == 0)
            mistake(); /* 256 steps */
    }
    if (!steps || (pt_tracks && steps != pt_steps) || pt_ntr + lanes > SONG_TRACKS)
        mistake();
    d_poke(lanes_at, lanes);
    pt_end = pt_w;
    pt_steps = steps;
    pt_ntr = (uint8_t)(pt_ntr + lanes);
    pt_tracks++;
}

/* END-PATTERN: the tracks into the kit's store */
static void end_pattern(void)
{
    uint16_t p = pt_at;
    uint8_t t = 0;
    if (!pt_on || !pt_tracks)
        mistake();
    pt_on = 0;
    if (b10_song_begin(pt_name, pt_n, pt_ntr, pt_steps, pt_wide, pt_need) != SONG_OK)
        mistake();
    for (uint8_t tr = 0; tr < pt_tracks; tr++) {
        uint8_t v = d_peek(p), lanes = d_peek(p + 1), k, s;
        p = (uint16_t)(p + 2);
        for (k = 0; k < lanes; k++)
            b10_song_voice((uint8_t)(t + k), v);
        for (s = 0; s < pt_steps; s++) {
            if (v == SONG_KIT_V) { /* a drum, 1, on each of its first h; else a hold */
                uint8_t h = d_peek(p), d = d_peek((uint16_t)(p + 1 + h));
                for (k = 0; k < lanes; k++) {
                    uint8_t g = k < h ? d_peek((uint16_t)(p + 1 + k)) : 0xFF;
                    b10_song_step((uint8_t)(t + k), g, k < h ? 1 : 0xFF, d);
                }
                p = (uint16_t)(p + h + 2);
            } else {
                b10_song_step(t, d_peek(p), d_peek(p + 1), d_peek(p + 2));
                p = (uint16_t)(p + 3);
            }
        }
        t = (uint8_t)(t + lanes);
    }
    b10_song_end();
    if (!b7_song_drums())
        mistake();
}

/* ( c-addr u -- ): the patterns named in the string into list; how many */
static uint8_t song_list(uint8_t *list)
{
    uint16_t u = pop(), a = pop(), k = 0;
    uint8_t n = 0;
    char t[SONG_NAME + 1];
    while (k < u) {
        uint8_t len = 0;
        while (k < u && d_peek(a + k) <= ' ')
            k++;
        uint16_t at = (uint16_t)(a + k);
        while (k < u && d_peek(a + k) > ' ') {
            char c = (char)d_peek(a + k++);
            if (len < SONG_NAME + 1)
                t[len] = c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
            len++;
        }
        if (!len)
            break;
        uint8_t p = len > SONG_NAME ? SONG_NONE : b10_song_find(t, len);
        if (p == SONG_NONE || n == SONG_LIST) {
            /* the name, for the message (from data space) */
            char e[SONG_NAME + 1];
            uint8_t m = len > SONG_NAME ? SONG_NAME : len;
            for (uint8_t i = 0; i < m; i++)
                e[i] = (char)d_peek((uint16_t)(at + i));
            b1_undefined(e, m);
        }
        list[n++] = p;
    }
    if (!n)
        f_abort(ERR_RANGE);
    return n;
}

/* a pattern's name from the line, in pt_name-like buf; its length */
static uint8_t pattern_name(char *buf)
{
    const char *at;
    uint8_t n = token(buf, &at);
    if (!n)
        f_abort(ERR_NONAME);
    if (n > SONG_NAME)
        f_abort(ERR_NAMELONG);
    return n;
}

BANKED_ENTRY void sys_dispatch9(uint8_t id)
{
    switch (id) {
    case X_PATTERN: /* PATTERN name */
        pt_n = pattern_name(pt_name);
        pt_on = 1;
        pt_tracks = pt_ntr = pt_steps = pt_wide = 0;
        for (uint8_t k = 0; k < 8; k++)
            pt_need[k] = 0;
        pt_at = pt_end = dp;
        break;
    case X_TRACK: /* ( voice -- ) the rest of the line */
        track(pop());
        break;
    case X_ENDPATTERN:
        end_pattern();
        break;
    case X_KIT:
        push(KIT_VOICE);
        break;
    case X_DRUM: { /* DRUM name ( -- n ) */
        char t[SONG_NAME + 1];
        const char *at;
        uint8_t n = token(t, &at), g = n <= SONG_NAME ? song_drum(t, n) : 0;
        if (!n)
            f_abort(ERR_NONAME);
        if (!g)
            b1_undefined(at, n);
        push(g);
        break;
    }
    case X_SETDRUM: { /* ( drum voice pitch -- ) */
        uint16_t p = pop();
        uint8_t v = (uint8_t)pop_in(0, 24), g = (uint8_t)pop_in(25, 87), lo = 0, hi = 0;
        if (v) {
            pitch_cell(p);
            if (!pitch_step((uint8_t)(v - 1), &lo, &hi))
                f_abort(ERR_RANGE);
        }
        if (!b7_song_drum_map(g, v ? (uint8_t)(v - 1) : SONG_NONE, lo, hi))
            mistake(); /* 12 drums on voices already */
        break;
    }
    case X_PLAYSONG:
    case X_LOOPSONG: { /* ( c-addr u -- ) */
        uint8_t list[SONG_LIST], n = song_list(list);
        b10_song_pool(list, n);
        b7_song_levels(); /* the FM instruments' levels, for the steps' volumes */
        b10_song_play(list, n, id == X_LOOPSONG);
        break;
    }
    case X_STOPSONG:
        b10_song_stop();
        break;
    case X_SONGQ:
        push(sg_on ? 0xFFFF : 0);
        break;
    case X_SETTEMPO:
        b10_song_tempo(pop_in(20, 300));
        break;
    case X_MUTE:
    case X_UNMUTE:
        b10_song_mute((uint8_t)(pop_in(1, KIT_VOICE) - 1), id == X_MUTE);
        break;
    case X_NEXTPATTERN:
        b10_song_next();
        break;
    case X_CURRENTPATTERN: { /* ( -- c-addr u ) */
        uint8_t p = b10_song_current(), k = 0;
        if (p != SONG_NONE) {
            /* the name is in bank 10's memory: read from there */
            uint16_t s = (uint16_t)(uintptr_t)b10_song_name(p);
            char c;
            while ((c = (char)cb_peek(SONG_PLAYER_BANK, (uint16_t)(s + k))) != 0)
                cur_name[k++] = c;
        }
        push((uint16_t)(uintptr_t)cur_name);
        push(k);
        break;
    }
    case X_BEATNUMBER:
        push(b10_song_beat());
        break;
    case X_FADE:
        b10_song_fade(pop_in(0, 32767));
        break;
    case X_ERASEPATTERN: { /* ERASEPATTERN name */
        char t[SONG_NAME + 1];
        uint8_t n = pattern_name(t), p = b10_song_find(t, n);
        if (p == SONG_NONE)
            b1_undefined(t, n);
        b10_song_erase(p);
        break;
    }
    case X_ERASEPATTERNS:
        b10_song_erase(SONG_NONE);
        break;
    }
}
