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
 * How it plays: PATTERN turns the lists into a table here (a step is 2
 * bytes: PSG frequency word, or FM key code and fraction; 0 0 a rest,
 * $FF $FF a hold; then, in a pattern with any volumes, a third, d: 63 -
 * the volume, 0 for a step without one), so the interrupt never reads
 * Logo's lists. Up to 16
 * patterns, in the store after this bank's code (most of 6 KB).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank23.text" rodata = ".bank23.rodata"
#define SDATA __attribute__((section(".bank23.data.song")))
#else
#define SDATA
#endif

#include "prims/song.h"

#include "core/bank.h"
#include "core/divide.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "services/motion.h"

#if defined(HAL_X16)
#include "hal/x16/sound.h"   /* vs_start */
#else
#define vs_start() ((void)0)
#endif

#if defined(HAL_X16)
#define SCONST __attribute__((section(".bank23.rodata.song")))
#else
#define SCONST
#endif

#define PAT_MAX   16   /* patterns */
#define PAT_NAME  15   /* characters in a name */
#define TRK_MAX   8    /* tracks in a pattern */
#define SONG_MAX  32   /* patterns in a song */

/* the patterns: pd_steps 0 for a free slot; the table at offset pd_lo/hi
   in the store, pd_ntr voices, then pd_steps rows of pd_ntr steps, each
   2 bytes, or 3 if pd_w (its steps have volumes) */
static SDATA char pd_name[PAT_MAX][PAT_NAME + 1] = {{0}};
static SDATA uint16_t used = 0;   /* bytes of the store in use */

/* The player's state (songirq.s reads and writes it too). ptr: the next
   row (on the X16 its address, on the host its offset); step: its
   number; vc: the pattern's voices; ent: which of the song's list (pat
   its pattern); pend: a song to start when this pattern ends (plist).
   acc: 256ths of a frame until the next step; len: a step's length,
   the same (tempo 120: 7.5 frames, $0780). mute: bit v of voices 0-23.
   lo, hi: the task's temporaries. On the X16 songirq.s defines them
   (so SELFTEST.PRG, which has the task but not this file, links). */
#if defined(HAL_X16)
#define SONGVAR extern volatile uint8_t
#define INIT(x)
#else
#define SONGVAR volatile uint8_t
#define INIT(x) = x
#endif
SONGVAR pd_lo[PAT_MAX], pd_hi[PAT_MAX], pd_ntr[PAT_MAX], pd_steps[PAT_MAX],
    pd_w[PAT_MAX], sg_w, sg_d, o_ntr, o_vc[TRK_MAX];
SONGVAR sg_ptr_lo, sg_ptr_hi, sg_step, sg_nsteps, sg_ntr, sg_vc[TRK_MAX], sg_pat,
    sg_ent, sg_n, sg_loop, sg_list[SONG_MAX], sg_pend, sg_pn, sg_ploop,
    sg_plist[SONG_MAX], sg_next, sg_acc_lo, sg_acc_hi, sg_len_lo INIT(0x80),
    sg_len_hi INIT(0x07), sg_mute[4], sg_lo, sg_hi, fd_on, fd_acc_lo, fd_acc_hi,
    fd_st_lo, fd_st_hi;

#if defined(HAL_X16)
extern uint8_t __song_store[];   /* logo.ld: after this bank's code */
#define STORE      __song_store
#define STORE_SIZE ((uint16_t)(0xBFFC - (uintptr_t)__song_store))
#define PTR(off)   ((uint16_t)(uintptr_t)(STORE + (off)))
#define SEI()      __asm__ volatile("sei")
#define CLI()      __asm__ volatile("cli")
void sg_load(uint8_t pat);   /* songirq.s: as load, for the interrupt */
#else
static uint8_t store[6144];
#define STORE      store
#define STORE_SIZE ((uint16_t)sizeof store)
#define PTR(off)   ((uint16_t)(off))
#define SEI()      ((void)0)
#define CLI()      ((void)0)
volatile uint8_t sg_on, sg_beats, mb_n, mb[SONG_MB * 4], sg_fade, kit_pool, kit_need[8];
#endif

static uint16_t off_of(uint8_t p) { return (uint16_t)(pd_lo[p] | pd_hi[p] << 8); }

/* a note for the voices: v (0-23, +$80 to let go), sg_lo, sg_hi, sg_d */
static void post(uint8_t v)
{
#if defined(HAL_X16)
    SEI();
    uint8_t n = mb_n;
    if (n < SONG_MB * 4) {
        mb[n] = v;
        mb[n + 1] = sg_lo;
        mb[n + 2] = sg_hi;
        mb[n + 3] = sg_d;
        mb_n = (uint8_t)(n + 4);
    }
    CLI();
#else
    voice_event(v, sg_lo, sg_hi, sg_d);
#endif
}

/* let go of the pattern's voices (interrupts off) */
static void release_all(void)
{
    sg_d = 0;
    for (uint8_t t = 0; t < sg_ntr; ++t)
        post((uint8_t)(sg_vc[t] | 0x80));
}

/* pattern p from its first step (interrupts off) */
static void load(uint8_t p)
{
#if defined(HAL_X16)
    sg_load(p);
#else
    uint16_t off = off_of(p);
    sg_pat = p;
    sg_ntr = pd_ntr[p];
    sg_nsteps = pd_steps[p];
    sg_w = pd_w[p];
    for (uint8_t t = 0; t < sg_ntr; ++t)
        sg_vc[t] = STORE[off + t];
    off = (uint16_t)(off + sg_ntr);
    sg_ptr_lo = (uint8_t)off;
    sg_ptr_hi = (uint8_t)(off >> 8);
    sg_step = 0;
#endif
}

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

/* the pattern named txt_a[0..n-1], or PAT_MAX */
static uint8_t find(uint8_t n)
{
    for (uint8_t p = 0; p < PAT_MAX; ++p) {
        if (!pd_steps[p])
            continue;
        uint8_t k = 0;
        while (k < n && pd_name[p][k] == txt_a[k])
            ++k;
        if (k == n && pd_name[p][k] == 0)
            return p;
    }
    return PAT_MAX;
}

/* a whole number lo..hi, else x is the mistake */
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

/* step x of a track on voice v (0-23): its 2 bytes in sg_lo, sg_hi, and
   its volume's d in sg_d */
__attribute__((noinline)) static void step_of(obj x, uint8_t v)
{
    obj step = x;
    bool vol = is_list(x);
    sg_d = 0;
    if (vol) {   /* [pitch volume] */
        if (x == NIL || cdr(x) == NIL || cdr(cdr(x)) != NIL)
            err_bad_input(x);
        sg_d = (uint8_t)(63 - int_of(car(cdr(x)), 0, 63));
        x = car(x);
        wide = true;
    }
    if (is_word(x) && !num_is_number_obj(x)) {
        uint8_t n = obj_text(x, txt_a);
        if (n == 1 && (txt_a[0] == '-' || txt_a[0] == '.')) {
            if (vol)
                err_bad_input(step);   /* a volume is a note's */
            sg_lo = sg_hi = txt_a[0] == '-' ? 0xFF : 0;
            return;
        }
    }
    uint16_t w = pitch_far(x, v < VOICES ? PITCH_PSG : PITCH_KEY);
    sg_lo = (uint8_t)w;
    sg_hi = (uint8_t)(w >> 8);
}

/* track tr's first item is the word kit */
static bool is_kit(obj tr) { return drum_of(car(tr)) == DRUM_KIT; }

/* kit step x: its drums in kit_g (kit_step's), how many (0: - or .), and
   its volume's d in sg_d */
static SDATA uint8_t kit_g[TRK_MAX], pat_need[8];   /* (and the pattern's drums) */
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
    sg_d = 0;
    if (r >> 8) {
        sg_d = (uint8_t)((r >> 8) - 1);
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
   track is kit_lanes of them, on KIT_V); written to the store at off
   when true, w bytes a step. The number of steps. */
static SDATA uint8_t tr_n;
static uint8_t tracks(obj l, uint8_t ntr, bool out, uint16_t off, uint8_t w)
{
    uint8_t steps = 0;
    uint8_t t = 0;
    bool kit = false;
    for (obj tl = l; tl != NIL; tl = cdr(tl)) {
        obj tr = car(tl);
        if (!is_list(tr) || tr == NIL)
            err_bad_input(tr);
        uint8_t v = KIT_V, lanes = 1;
        if (is_kit(tr)) {
            if (kit)
                err_bad_input(tr);   /* one kit a pattern */
            kit = true;
            lanes = kit_lanes(tr);
        } else {
            v = (uint8_t)(int_of(car(tr), 1, VOICES + FM_VOICES) - 1);
            if (!out)
                for (obj u = l; u != tl; u = cdr(u))   /* one track a voice */
                    if (!is_kit(car(u)) && int_of(car(car(u)), 1, VOICES + FM_VOICES) - 1 == v)
                        err_bad_input(tr);
        }
        if (t + lanes > TRK_MAX)
            err_bad_input(l);
        uint8_t n = 0;
        uint16_t p = (uint16_t)(off + ntr + t * w);
        for (obj s = cdr(tr); s != NIL; s = cdr(s)) {
            if (n == 255)
                err_bad_input(tr);
            uint8_t h = 0;
            if (v == KIT_V)
                h = kit_step_of(car(s));
            else
                step_of(car(s), v);
            if (out) {
                for (uint8_t k = 0; k < lanes; ++k) {
                    uint16_t q = (uint16_t)(p + k * w);
                    if (v == KIT_V) {   /* a drum, 1; or a hold */
                        sg_lo = k < h ? kit_g[k] : 0xFF;
                        sg_hi = k < h ? 1 : 0xFF;
                    }
                    STORE[q] = sg_lo;
                    STORE[q + 1] = sg_hi;
                    if (w == 3)
                        STORE[q + 2] = sg_d;
                }
                p = (uint16_t)(p + ntr * w);
            }
            ++n;
        }
        if (n == 0 || (t && n != steps))
            err_bad_input(tr);   /* every track as long as the first */
        steps = n;
        if (out)
            for (uint8_t k = 0; k < lanes; ++k)
                STORE[off + t + k] = v;
        t = (uint8_t)(t + lanes);
    }
    tr_n = t;
    return steps;
}

/* kit_need: the drums every stored pattern's kit hits, but pattern
   skip's (PAT_MAX: none) */
__attribute__((noinline)) static void need(uint8_t skip)
{
    for (uint8_t k = 0; k < 8; ++k)
        kit_need[k] = 0;
    for (uint8_t p = 0; p < PAT_MAX; ++p) {
        if (!pd_steps[p] || p == skip)
            continue;
        uint16_t off = off_of(p);
        uint8_t ntr = pd_ntr[p], w = pd_w[p] ? 3 : 2;
        for (uint8_t t = 0; t < ntr; ++t) {
            if (STORE[off + t] != KIT_V)
                continue;
            uint16_t q = (uint16_t)(off + ntr + t * w);
            for (uint8_t st = 0; st < pd_steps[p]; ++st, q = (uint16_t)(q + ntr * w))
                if (STORE[q + 1] != 0xFF)
                    need_bit((uint8_t *)kit_need, STORE[q]);
        }
    }
}

/* take pattern p (old bytes) out of the store: the later ones move down
   (interrupts off; p is not the one playing) */
__attribute__((noinline)) static void take_out(uint8_t p, uint16_t old)
{
    uint16_t at = off_of(p);
    uint8_t *d = STORE + at;
    for (uint16_t n = (uint16_t)(used - at - old); n; --n, ++d)
        *d = d[old];
    used = (uint16_t)(used - old);
    for (uint8_t q = 0; q < PAT_MAX; ++q) {
        uint16_t o = off_of(q);
        if (pd_steps[q] && o > at) {
            o = (uint16_t)(o - old);
            pd_lo[q] = (uint8_t)o;
            pd_hi[q] = (uint8_t)(o >> 8);
        }
    }
    uint16_t ptr = (uint16_t)(sg_ptr_lo | sg_ptr_hi << 8);
    if (sg_on && sg_pat != p && ptr > PTR(at)) {
        ptr = (uint16_t)(ptr - old);
        sg_ptr_lo = (uint8_t)ptr;
        sg_ptr_hi = (uint8_t)(ptr >> 8);
    }
    pd_steps[p] = 0;   /* free */
}

static obj op_stop(void);

/* the bytes pattern p takes in the store */
__attribute__((noinline)) static uint16_t pat_size(uint8_t p)
{
    return (uint16_t)(pd_ntr[p] + (uint16_t)pd_steps[p] * pd_ntr[p] * (pd_w[p] ? 3 : 2));
}

/* ERASEPATTERN "name, ERASEPATTERNS (all) (2026-12-24): a song playing
   stops first */
__attribute__((noinline)) static obj op_erase(bool all)
{
    uint8_t p = PAT_MAX;
    if (!all && (p = find(name_text(pargs[0]))) == PAT_MAX)
        err_bad_input(pargs[0]);
    op_stop();
    SEI();
    for (uint8_t q = 0; q < PAT_MAX; ++q)
        if (pd_steps[q] && (all || q == p)) {
            take_out(q, pat_size(q));
            pd_name[q][0] = 0;
        }
    CLI();
    need(PAT_MAX);
    return NOVALUE;
}

static obj op_pattern(void)
{
    uint8_t n = name_text(pargs[0]);
    if (n == 0 || n > PAT_NAME)
        err_bad_input(pargs[0]);
    obj l = pargs[1];
    if (!is_list(l) || l == NIL)
        err_bad_input(l);
    wide = false;
    for (uint8_t k = 0; k < 8; ++k)
        pat_need[k] = 0;
    uint8_t steps = tracks(l, 0, false, 0, 0);   /* every mistake first */
    uint8_t ntr = tr_n;
    uint8_t w = wide ? 3 : 2;
    uint16_t size = (uint16_t)(ntr + (uint16_t)steps * ntr * w);
    n = name_text(pargs[0]);   /* (the steps used txt_a) */
    uint8_t p = find(n);
    uint16_t old = p < PAT_MAX ? pat_size(p) : 0;
    if (used - old + size > STORE_SIZE)
        err_simple(0, BSTR("No room for that pattern"));
    /* the drums with it (and not the one it replaces): KIT_SLOTS at most,
       as the PATTERN stub copies them (prims/voices.c) */
    need(p);
    uint8_t nd = 0;
    for (uint8_t k = 0; k < 8; ++k) {
        kit_need[k] |= pat_need[k];
        for (uint8_t b = kit_need[k]; b; b &= (uint8_t)(b - 1))
            ++nd;
    }
    if (nd > KIT_SLOTS) {
        need(PAT_MAX);
        err_simple(0, BSTR("Too many different drums (10)"));
    }
    if (p == PAT_MAX) {
        for (p = 0; p < PAT_MAX && pd_steps[p]; ++p)
            ;
        if (p == PAT_MAX)
            err_simple(0, BSTR("Too many patterns (16)"));
    }
    SEI();
    bool playing = sg_on && sg_pat == p && pd_steps[p];
    if (playing)
        release_all();
    if (old)   /* take the old one out (free while it is written) */
        take_out(p, old);
    CLI();
    tracks(l, ntr, true, used, w);
    n = name_text(pargs[0]);
    for (uint8_t k = 0; k <= n; ++k)
        pd_name[p][k] = k < n ? txt_a[k] : 0;
    SEI();
    pd_lo[p] = (uint8_t)used;
    pd_hi[p] = (uint8_t)(used >> 8);
    pd_ntr[p] = ntr;
    pd_steps[p] = steps;
    pd_w[p] = (uint8_t)(w == 3);
    used = (uint16_t)(used + size);
    if (playing)
        load(p);   /* it starts again, as it is now */
    CLI();
    return NOVALUE;
}

/* PLAYSONG or LOOPSONG (start); SOP_KITPOOL: only kit_pool for it, so
   the stub can give the song's FM voices their instruments back first */
static obj op_song(bool loop, bool start)
{
    obj l = pargs[0];
    uint8_t list[SONG_MAX];
    uint8_t n = 0;
    if (is_word(l))
        l = cons(l, NIL);
    if (!is_list(l) || l == NIL)
        err_bad_input(pargs[0]);
    for (; l != NIL; l = cdr(l)) {
        if (n == SONG_MAX)
            err_bad_input(pargs[0]);
        uint8_t p = find(name_text(car(l)));
        if (p == PAT_MAX)
            err_bad_input(car(l));
        list[n++] = p;
    }
    vs_start();   /* the 60 Hz dispatcher (sound.c) */
    SEI();
    /* the kit's FM channels: 17-22 less those the songs' tracks use
       (this one's and, if one plays, that one's too) */
    uint8_t fm = 0;
    for (uint8_t k = 0; k < n + (sg_on ? sg_n : 0); ++k) {
        uint8_t p = k < n ? list[k] : sg_list[k - n];
        uint16_t off = off_of(p);
        for (uint8_t t = 0; t < pd_ntr[p]; ++t) {
            uint8_t v = STORE[off + t];
            if (v >= VOICES && v < KIT_V)
                fm |= (uint8_t)(1u << (v - VOICES));
        }
    }
    kit_pool = (uint8_t)(~fm & 0x3F);
    if (!start) {
        CLI();
        return NOVALUE;
    }
    if (sg_on) {   /* after the pattern playing */
        for (uint8_t k = 0; k < n; ++k)
            sg_plist[k] = list[k];
        sg_pn = n;
        sg_ploop = loop;
        sg_pend = 1;
    } else {
        for (uint8_t k = 0; k < n; ++k)
            sg_list[k] = list[k];
        sg_n = n;
        sg_loop = loop;
        sg_ent = 0;
        sg_pend = 0;
        sg_next = 0;
        fd_on = 0;
        sg_fade = 0;
        load(list[0]);
        sg_acc_lo = sg_acc_hi = 0;   /* its first step in the next frame */
        sg_on = 1;
    }
    CLI();
    return NOVALUE;
}

static obj op_stop(void)
{
    SEI();
    if (sg_on)
        release_all();   /* (faded still, if fading: sg_fade stays) */
    sg_on = 0;
    sg_pend = 0;
    fd_on = 0;
    CLI();
    return NOVALUE;
}

static obj op_tempo(void)
{
    uint16_t bpm = (uint16_t)int_of(pargs[0], 20, 300);
    /* 256ths of a frame a step: 60 s * 60 frames * 256 / (bpm * 4) */
    uint16_t len = (uint16_t)(udiv16(57600u, bpm) << 2);
    SEI();
    sg_len_lo = (uint8_t)len;
    sg_len_hi = (uint8_t)(len >> 8);
    CLI();
    return NOVALUE;
}

static obj op_mute(bool mute)
{
    uint8_t v;
    if (drum_of(pargs[0]) == DRUM_KIT)
        v = KIT_V;   /* MUTE "kit */
    else
        v = (uint8_t)(int_of(pargs[0], 1, VOICES + FM_VOICES) - 1);
    uint8_t bit = (uint8_t)(1u << (v & 7));
    SEI();
    if (mute) {
        sg_mute[v >> 3] |= bit;
        if (sg_on)
            post((uint8_t)(v | 0x80));
    } else {
        sg_mute[v >> 3] &= (uint8_t)~bit;
    }
    CLI();
    return NOVALUE;
}

static obj op_fade(void)
{
    uint16_t t = (uint16_t)int_of(pargs[0], 0, 32767);
    if (!sg_on)
        return NOVALUE;
    SEI();
    uint16_t acc = fd_on ? (uint16_t)(fd_acc_lo | fd_acc_hi << 8) : 0;
    CLI();
    /* the rest of the way, to 63 * 256, in t frames (at least 1 a frame) */
    uint16_t st = (uint16_t)(63 * 256 - acc);
    if (t)
        st = udiv16(st, t);
    if (!st)
        st = 1;
    SEI();
    if (!fd_on) {
        fd_acc_lo = fd_acc_hi = 0;
        fd_on = 1;
    }
    fd_st_lo = (uint8_t)st;
    fd_st_hi = (uint8_t)(st >> 8);
    CLI();
    return NOVALUE;
}

static obj op_current(void)
{
    if (!sg_on)
        return NIL;
    uint8_t p = sg_pat;
    uint8_t k = 0;
    for (; pd_name[p][k]; ++k)
        txt_a[k] = pd_name[p][k];
    txt_a[k] = 0;
    return intern_cstr(txt_a);
}

static obj op_beat(void)
{
    uint8_t s = sg_step;
    if (!sg_on || s == 0)
        return mkfix(0);
    return mkfix(((s - 1) >> 2) + 1);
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
        return op_stop();
    case SOP_SONGP:
        return truth_obj(sg_on);
    case SOP_SETTEMPO:
        return op_tempo();
    case SOP_MUTE:
        return op_mute(true);
    case SOP_UNMUTE:
        return op_mute(false);
    case SOP_NEXTPATTERN:
        if (sg_on)
            sg_next = 1;
        return NOVALUE;
    case SOP_CURRENT:
        return op_current();
    case SOP_FADE:
        return op_fade();
    case SOP_ERASE:
        return op_erase(false);
    case SOP_ERASEALL:
        return op_erase(true);
    default:
        return op_beat();
    }
}

#if !defined(HAL_X16)
/* The host's player, a frame: what songirq.s does on the X16, step for
   step (hal_host.c calls it before the voices' frame, as vs_irq does) */
static bool muted(uint8_t v) { return sg_mute[v >> 3] & (1u << (v & 7)); }

/* FADE's end: the voices cut, the song waiting started or the song
   stopped (songirq.s fd_end) */
static void take_pend(void)
{
    for (uint8_t k = 0; k < sg_pn; ++k)
        sg_list[k] = sg_plist[k];
    sg_n = sg_pn;
    sg_loop = sg_ploop;
    sg_pend = 0;
    sg_ent = 0;
}

static void fd_end(void)
{
    sg_d = 0xFF;
    for (uint8_t t = 0; t < sg_ntr; ++t)
        post((uint8_t)(sg_vc[t] | 0x80));
    fd_on = 0;
    sg_fade = 0;
    if (!sg_pend) {
        sg_on = 0;
        return;
    }
    take_pend();
    sg_acc_lo = sg_acc_hi = 0;
    load(sg_list[0]);
}

void song_tick(void)
{
    if (!sg_on)
        return;
    if (fd_on) {
        uint16_t f = (uint16_t)(fd_acc_lo | fd_acc_hi << 8);
        uint32_t n = (uint32_t)f + (uint16_t)(fd_st_lo | fd_st_hi << 8);
        if (n >= 63 * 256) {
            fd_end();
            return;
        }
        fd_acc_lo = (uint8_t)n;
        fd_acc_hi = (uint8_t)(n >> 8);
        sg_fade = fd_acc_hi;
    }
    uint16_t acc = (uint16_t)(sg_acc_lo | sg_acc_hi << 8);
    acc = (uint16_t)(acc - 0x100);
    if ((int16_t)acc > 0) {
        sg_acc_lo = (uint8_t)acc;
        sg_acc_hi = (uint8_t)(acc >> 8);
        return;
    }
    acc = (uint16_t)(acc + (uint16_t)(sg_len_lo | sg_len_hi << 8));
    sg_acc_lo = (uint8_t)acc;
    sg_acc_hi = (uint8_t)(acc >> 8);
    if (sg_step == sg_nsteps || (sg_next && (sg_step & 3) == 0)) {
        o_ntr = sg_ntr;   /* to let go of those the next doesn't have */
        for (uint8_t t = 0; t < sg_ntr; ++t)
            o_vc[t] = sg_vc[t];
        sg_next = 0;
        if (sg_pend && !fd_on) {
            take_pend();
        } else if (++sg_ent == sg_n) {
            if (!sg_loop) {
                if (fd_on) {
                    fd_end();
                    return;
                }
                release_all();
                sg_on = 0;
                return;
            }
            sg_ent = 0;
        }
        load(sg_list[sg_ent]);
        sg_d = 0;
        for (uint8_t o = 0; o < o_ntr; ++o) {
            uint8_t t = 0;
            while (t < sg_ntr && sg_vc[t] != o_vc[o])
                ++t;
            if (t == sg_ntr)
                post((uint8_t)(o_vc[o] | 0x80));
        }
    }
    if ((sg_step & 3) == 0) {
        ++sg_beats;
        ev_any = 1;
    }
    uint16_t p = (uint16_t)(sg_ptr_lo | sg_ptr_hi << 8);
    for (uint8_t t = 0; t < sg_ntr; ++t, p = (uint16_t)(p + 2 + sg_w)) {
        sg_lo = STORE[p];
        sg_hi = STORE[p + 1];
        sg_d = sg_w ? STORE[p + 2] : 0;
        uint8_t v = sg_vc[t];
        if ((sg_lo == 0xFF && sg_hi == 0xFF) || muted(v))
            continue;
        post(sg_lo == 0 && sg_hi == 0 ? (uint8_t)(v | 0x80) : v);
    }
    sg_ptr_lo = (uint8_t)p;
    sg_ptr_hi = (uint8_t)(p >> 8);
    ++sg_step;
}
#endif
