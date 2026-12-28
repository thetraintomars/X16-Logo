/* song.c — songs' patterns and the calls that play them (song.h): in
   SONG_BANK on the X16 if defined (song_place.h), the same on a PC. Part
   of x16-kit (MIT licence; see README.md). From X16 Logo's prims/song.c,
   without its notation (reading PATTERN's lists stays Logo's).

   The store: each pattern's voices (one byte a track), then its rows,
   a step from each track in turn, 2 bytes each (3 if the pattern is
   wide: then d), so the interrupt reads them in order and never needs
   the program's own data. song_task.S plays it on the X16, song_host.c
   on a PC, step for step alike: keep the three alike. */
#include "song_place.h"
#if defined(__mos__) && defined(SONG_BANK)
SONG_PLACE(SONG_BANK)
#define SDATA SONG_DATA(SONG_BANK, song)
#else
#define SDATA
#endif

#include "song.h"

#if defined(__mos__)
#include "vsync.h"
#define SONG_SEI() __asm__ volatile("sei" ::: "memory")
#define SONG_CLI() __asm__ volatile("cli" ::: "memory")
#else
#define SONG_SEI() ((void)0)
#define SONG_CLI() ((void)0)
#undef SONG_ON_START
#define SONG_ON_START() ((void)0)
#endif

static SDATA char pd_name[SONG_PATTERNS][SONG_NAME + 1] = {{0}};
static SDATA uint16_t used = 0; /* bytes of the store in use */

/* The player's state (song_task.S reads and writes it too). ptr: the
   next row (on the X16 its address, on a PC its offset); step: its
   number; vc: the pattern's voices; ent: which of the song's list (pat
   its pattern); pend: a song to start when this pattern ends (plist).
   acc: 256ths of a frame until the next step; len: a step's length,
   the same (tempo 120: 7.5 frames, $0780). mute: bit v of voices 0-24.
   lo, hi: the task's temporaries. On the X16 song_task.S defines them. */
#if defined(__mos__)
#define SONGVAR extern volatile uint8_t
#define INIT(x)
#else
#define SONGVAR volatile uint8_t
#define INIT(x) = x
#endif
SONGVAR pd_lo[SONG_PATTERNS], pd_hi[SONG_PATTERNS], pd_ntr[SONG_PATTERNS],
    pd_steps[SONG_PATTERNS], pd_w[SONG_PATTERNS], sg_w, sg_d, o_ntr, o_vc[SONG_TRACKS];
SONGVAR sg_ptr_lo, sg_ptr_hi, sg_step, sg_nsteps, sg_ntr, sg_vc[SONG_TRACKS], sg_pat, sg_ent,
    sg_n, sg_loop, sg_list[SONG_LIST], sg_pend, sg_pn, sg_ploop, sg_plist[SONG_LIST], sg_next,
    sg_acc_lo, sg_acc_hi, sg_len_lo INIT(0x80), sg_len_hi INIT(0x07), sg_mute[4], sg_lo, sg_hi,
    fd_on, fd_acc_lo, fd_acc_hi, fd_st_lo, fd_st_hi;

#if defined(__mos__)
#if defined(SONG_STORE)
extern uint8_t SONG_STORE[];
#define STORE SONG_STORE
#else
uint8_t song_store[SONG_STORE_SIZE] SDATA;
#define STORE song_store
#endif
#define PTR(off) ((uint16_t)(uintptr_t)(STORE + (off)))
void sg_load(uint8_t pat); /* song_task.S: as load, for the interrupt */
#else
static uint8_t store[SONG_STORE_SIZE];
#define STORE store
#define PTR(off) ((uint16_t)(off))
volatile uint8_t sg_on, sg_beats, mb_n, mb[SONG_MB * 4], sg_fade, kit_pool, kit_need[8];
void song_host_event(uint8_t v, uint8_t lo, uint8_t hi, uint8_t d); /* song_host.c */
#endif

#if defined(SONG_UDIV16)
#define div16 SONG_UDIV16
#else
/* a 16-bit divide by shifts: llvm-mos's would go resident */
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

static uint16_t off_of(uint8_t p) { return (uint16_t)(pd_lo[p] | pd_hi[p] << 8); }

/* a note for the voices: v (0-24, +$80 to let go), sg_lo, sg_hi, sg_d;
   on a PC played at once (song_host.c) */
static void post(uint8_t v)
{
#if defined(__mos__)
    SONG_SEI();
    uint8_t n = mb_n;
    if (n < SONG_MB * 4) {
        mb[n] = v;
        mb[n + 1] = sg_lo;
        mb[n + 2] = sg_hi;
        mb[n + 3] = sg_d;
        mb_n = (uint8_t)(n + 4);
    }
    SONG_CLI();
#else
    song_host_event(v, sg_lo, sg_hi, sg_d);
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
#if defined(__mos__)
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

uint8_t song_find(const char *name, uint8_t n)
{
    for (uint8_t p = 0; p < SONG_PATTERNS; ++p) {
        if (!pd_steps[p])
            continue;
        uint8_t k = 0;
        while (k < n && pd_name[p][k] == name[k])
            ++k;
        if (k == n && pd_name[p][k] == 0)
            return p;
    }
    return SONG_NONE;
}

const char *song_name(uint8_t p) { return pd_name[p]; }

static void need_bit(volatile uint8_t *b, uint8_t g)
{
    g = (uint8_t)(g - 25);
    b[g >> 3] |= (uint8_t)(1u << (g & 7));
}

/* kit_need: the drums every stored pattern's kit hits, but pattern
   skip's (SONG_NONE: none) */
__attribute__((noinline)) static void need(uint8_t skip)
{
    for (uint8_t k = 0; k < 8; ++k)
        kit_need[k] = 0;
    for (uint8_t p = 0; p < SONG_PATTERNS; ++p) {
        if (!pd_steps[p] || p == skip)
            continue;
        uint16_t off = off_of(p);
        uint8_t ntr = pd_ntr[p], w = pd_w[p] ? 3 : 2;
        for (uint8_t t = 0; t < ntr; ++t) {
            if (STORE[off + t] != SONG_KIT_V)
                continue;
            uint16_t q = (uint16_t)(off + ntr + t * w);
            for (uint8_t st = 0; st < pd_steps[p]; ++st, q = (uint16_t)(q + ntr * w))
                if (STORE[q + 1] != 0xFF)
                    need_bit(kit_need, STORE[q]);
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
    for (uint8_t q = 0; q < SONG_PATTERNS; ++q) {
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
    pd_steps[p] = 0; /* free */
}

/* the bytes pattern p takes in the store */
__attribute__((noinline)) static uint16_t pat_size(uint8_t p)
{
    return (uint16_t)(pd_ntr[p] + (uint16_t)pd_steps[p] * pd_ntr[p] * (pd_w[p] ? 3 : 2));
}

__attribute__((noinline)) void song_stop(void)
{
    SONG_SEI();
    if (sg_on)
        release_all(); /* (faded still, if fading: sg_fade stays) */
    sg_on = 0;
    sg_pend = 0;
    fd_on = 0;
    SONG_CLI();
}

void song_erase(uint8_t p)
{
    song_stop();
    SONG_SEI();
    for (uint8_t q = 0; q < SONG_PATTERNS; ++q)
        if (pd_steps[q] && (p == SONG_NONE || q == p)) {
            take_out(q, pat_size(q));
            pd_name[q][0] = 0;
        }
    SONG_CLI();
    need(SONG_NONE);
}

/* the pattern being written (song_begin to song_end) */
static SDATA uint8_t b_p, b_ntr, b_steps, b_w, b_playing;
static SDATA uint16_t b_size, b_row, b_at[SONG_TRACKS]; /* a row's bytes; each track's next step */

uint8_t song_begin(const char *name, uint8_t n, uint8_t ntr, uint8_t steps, bool wide,
                   const uint8_t pneed[8])
{
    uint8_t p = song_find(name, n);
    uint8_t w = wide ? 3 : 2;
    uint16_t size = (uint16_t)(ntr + (uint16_t)steps * ntr * w);
    uint16_t old = p != SONG_NONE ? pat_size(p) : 0;
    if (used - old + size > SONG_STORE_SIZE)
        return SONG_E_ROOM;
    /* the drums with it (and not the one it replaces): SONG_KIT_SLOTS at
       most, as song_drums copies them */
    need(p);
    uint8_t nd = 0;
    for (uint8_t k = 0; k < 8; ++k) {
        kit_need[k] |= pneed[k];
        for (uint8_t b = kit_need[k]; b; b &= (uint8_t)(b - 1))
            ++nd;
    }
    if (nd > SONG_KIT_SLOTS) {
        need(SONG_NONE);
        return SONG_E_DRUMS;
    }
    if (p == SONG_NONE) {
        for (p = 0; p < SONG_PATTERNS && pd_steps[p]; ++p)
            ;
        if (p == SONG_PATTERNS) {
            need(SONG_NONE);
            return SONG_E_PATTERNS;
        }
    }
    SONG_SEI();
    b_playing = sg_on && sg_pat == p && pd_steps[p];
    if (b_playing)
        release_all();
    if (old) /* take the old one out (free while it is written) */
        take_out(p, old);
    SONG_CLI();
    for (uint8_t k = 0; k <= n; ++k)
        pd_name[p][k] = k < n ? name[k] : 0;
    b_p = p;
    b_ntr = ntr;
    b_steps = steps;
    b_w = w;
    b_size = size;
    b_row = (uint16_t)(ntr * w);
    return SONG_OK;
}

void song_voice(uint8_t t, uint8_t v)
{
    uint16_t q = (uint16_t)(used + b_ntr);
    STORE[used + t] = v;
    for (uint8_t k = 0; k < t; ++k) /* its first step: t steps into the row */
        q = (uint16_t)(q + b_w);
    b_at[t] = q;
}

void song_step(uint8_t t, uint8_t lo, uint8_t hi, uint8_t d)
{
    uint16_t q = b_at[t];
    STORE[q] = lo;
    STORE[q + 1] = hi;
    if (b_w == 3)
        STORE[q + 2] = d;
    b_at[t] = (uint16_t)(q + b_row);
}

void song_end(void)
{
    uint8_t p = b_p;
    SONG_SEI();
    pd_lo[p] = (uint8_t)used;
    pd_hi[p] = (uint8_t)(used >> 8);
    pd_ntr[p] = b_ntr;
    pd_steps[p] = b_steps;
    pd_w[p] = (uint8_t)(b_w == 3);
    used = (uint16_t)(used + b_size);
    if (b_playing)
        load(p); /* it starts again, as it is now */
    SONG_CLI();
}

void song_pool(const uint8_t *list, uint8_t n)
{
    /* the kit's FM channels: 0-5 less those the songs' tracks use (this
       one's and, if one plays, that one's too) */
    uint8_t fm = 0;
    SONG_SEI();
    for (uint8_t k = 0; k < n + (sg_on ? sg_n : 0); ++k) {
        uint8_t p = k < n ? list[k] : sg_list[k - n];
        uint16_t off = off_of(p);
        for (uint8_t t = 0; t < pd_ntr[p]; ++t) {
            uint8_t v = STORE[off + t];
            if (v >= 16 && v < SONG_KIT_V)
                fm |= (uint8_t)(1u << (v - 16));
        }
    }
    kit_pool = (uint8_t)(~fm & 0x3F);
    SONG_CLI();
}

void song_play(const uint8_t *list, uint8_t n, bool loop)
{
    SONG_ON_START(); /* the 60 Hz dispatcher */
    SONG_SEI();
    if (sg_on) { /* after the pattern playing */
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
        sg_acc_lo = sg_acc_hi = 0; /* its first step in the next frame */
        sg_on = 1;
    }
    SONG_CLI();
}

void song_tempo(uint16_t bpm)
{
    /* 256ths of a frame a step: 60 s * 60 frames * 256 / (bpm * 4) */
    uint16_t len = (uint16_t)(div16(57600u, bpm) << 2);
    SONG_SEI();
    sg_len_lo = (uint8_t)len;
    sg_len_hi = (uint8_t)(len >> 8);
    SONG_CLI();
}

void song_mute(uint8_t v, bool mute)
{
    uint8_t bit = (uint8_t)(1u << (v & 7));
    SONG_SEI();
    if (mute) {
        sg_mute[v >> 3] |= bit;
        if (sg_on) /* (with the last step's d, as Logo's MUTE always has) */
            post((uint8_t)(v | 0x80));
    } else {
        sg_mute[v >> 3] &= (uint8_t)~bit;
    }
    SONG_CLI();
}

void song_next(void)
{
    if (sg_on)
        sg_next = 1;
}

void song_fade(uint16_t t)
{
    if (!sg_on)
        return;
    SONG_SEI();
    uint16_t acc = fd_on ? (uint16_t)(fd_acc_lo | fd_acc_hi << 8) : 0;
    SONG_CLI();
    /* the rest of the way, to 63 * 256, in t frames (at least 1 a frame) */
    uint16_t st = (uint16_t)(63 * 256 - acc);
    if (t)
        st = div16(st, t);
    if (!st)
        st = 1;
    SONG_SEI();
    if (!fd_on) {
        fd_acc_lo = fd_acc_hi = 0;
        fd_on = 1;
    }
    fd_st_lo = (uint8_t)st;
    fd_st_hi = (uint8_t)(st >> 8);
    SONG_CLI();
}

uint8_t song_current(void) { return sg_on ? sg_pat : SONG_NONE; }

uint8_t song_beat(void)
{
    uint8_t s = sg_step;
    if (!sg_on || s == 0)
        return 0;
    return (uint8_t)(((s - 1) >> 2) + 1);
}

#if !defined(__mos__)
/* The host's player, a frame: what song_task.S does on the X16, step
   for step (song_host.c calls it before the mailbox's notes) */
static bool muted(uint8_t v) { return sg_mute[v >> 3] & (1u << (v & 7)); }

/* the song waiting becomes the song (song_task.S take_pend) */
static void take_pend(void)
{
    for (uint8_t k = 0; k < sg_pn; ++k)
        sg_list[k] = sg_plist[k];
    sg_n = sg_pn;
    sg_loop = sg_ploop;
    sg_pend = 0;
    sg_ent = 0;
}

/* FADE's end: the voices cut, the song waiting started or the song
   stopped (song_task.S fd_end) */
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

#if defined(SONG_BEAT_FLAG)
extern volatile uint8_t SONG_BEAT_FLAG;
#endif

void song_player_tick(void)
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
        o_ntr = sg_ntr; /* to let go of those the next doesn't have */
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
#if defined(SONG_BEAT_FLAG)
        SONG_BEAT_FLAG = 1;
#endif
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
