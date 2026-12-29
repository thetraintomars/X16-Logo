/* main.c — the Forth prototype's resident part: loads the banks, reaches
   the word headers (kept in bank HDR_BANK), reads lines, and the helpers that reach other
   banks for the interpreter (which runs in a bank and may not switch
   banks itself).

   FORTH_TEST_FILE: read TEST.IN from the card instead of the keyboard,
   with emutest.h's markers, for the emulator tests and benchmarks. */
#include <cbm.h>
#include <stdint.h>

#include "../../x16-kit/banks/bankload.h"
#include "../../x16-kit/emutest/emutest.h"
#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "gfx.h"   /* x16-kit/gfx (gfx_config.h: its banks) */
#include "vsync.h" /* x16-kit/vsync: the sound words' 60 Hz tasks (vstasks.s) */
#include "fm.h"    /* x16-kit/fm, psg and song: the engines main.c's stubs reach */
#include "psg.h"
#include "song.h"
#include "input.h"   /* x16-kit/input: ms_on, for stop_tasks */
#include "sprite.h" /* x16-kit/sprite: sprite_shutdown */
#include "edit.h"   /* x16-kit/edit: ed_op, ed_screen (EDIT, edit18.c) */
#include "console.h" /* x16-kit/console: the prompt (fcon.c) */
#include "turtle.h"
#include <cx16.h>
#include "fsys.h"

char tib[TIBMAX];
uint8_t tlen;
uint8_t bye_flag;
char err_name[32];
/* FAST's 8 KB of ordinary RAM (fsys.h) */
uint8_t fast_mem[FAST_SIZE];
#if defined(FORTH_DATA_LOW)
uint8_t data_low[8192];
#endif

FAR_WRAPPER uint8_t cb_peek(uint8_t bank, uint16_t a)
{
    uint8_t old = RAM_BANK, v;
    RAM_BANK = bank;
    v = *(volatile uint8_t *)a;
    RAM_BANK = old;
    return v;
}

FAR_WRAPPER void cb_poke(uint8_t bank, uint16_t a, uint8_t v)
{
    uint8_t old = RAM_BANK;
    RAM_BANK = bank;
    *(volatile uint8_t *)a = v;
    RAM_BANK = old;
}

FAR_WRAPPER void cb_copy(uint8_t to, uint8_t from, uint16_t a, uint16_t n)
{
    uint8_t old = RAM_BANK;
    for (; n; n--, a++) {
        uint8_t v;
        RAM_BANK = from;
        v = *(volatile uint8_t *)a;
        RAM_BANK = to;
        *(volatile uint8_t *)a = v;
    }
    RAM_BANK = old;
}

/* data space's page for address a ($A000-$FFFF): its bank, and a as
   seen in the window at $A000 */
#define D_BANK(a) ((uint8_t)(DATA_BANK + ((a) >> 13) - 5))
#define D_WIN(a) ((uint16_t)(((a) & 0x1FFF) | 0xA000))

FAR_WRAPPER uint8_t d_peek(uint16_t a)
{
    return a >= 0xA000 ? cb_peek(D_BANK(a), D_WIN(a)) : *(volatile uint8_t *)a;
}

FAR_WRAPPER void d_poke(uint16_t a, uint8_t v)
{
    if (a >= 0xA000)
        cb_poke(D_BANK(a), D_WIN(a), v);
    else
        *(volatile uint8_t *)a = v;
}

/* ---- the headers: in their own banks, HDR_BANK and NAME_BANK ---------------

   The table lives in banks HDR_BANK (the fields: hdr18.c's struct htab)
   and NAME_BANK (the names), so it takes no resident RAM. Resident here
   only what must be (2026-12-29: room for Forth inside Logo): find's
   front, which copies the name into hname while the caller's bank is
   still mapped (a name may be in it: bank 2's start-up table), then
   scans with resident.s's r_find; and add_header's front, the same.
   The rest is hdr18.c's, in bank 18, reached through stubs: hdr_get
   (a word's fields into hd), hdr_flags, hdr_name (into hname), and
   add_header's writing. Results come back in resident variables: hd
   for a word's fields, hname for its name. */

struct hdr hd;
char hname[NAMEMAX + 1];

int16_t r_find(uint8_t len); /* resident.s */
FARV_STUB(hdr_get, (uint16_t i), (i), SYS18_BANK, hdr_get_b)
FARV_STUB(hdr_flags, (uint16_t i, uint8_t set, uint8_t clear), (i, set, clear), SYS18_BANK, hdr_flags_b)
FAR_STUB(uint8_t, hdr_name, (uint16_t i), (i), SYS18_BANK, hdr_name_b)
FARV_STUB(b18_hash_init, (void), (), SYS18_BANK, hash_init)
FARV_STUB(b18_hash_trim, (void), (), SYS18_BANK, hash_trim)
FAR_STUB(uint16_t, b18_add_header, (uint8_t len, uint16_t xt, uint8_t flags, uint16_t val, uint8_t ilen),
         (len, xt, flags, val, ilen), SYS18_BANK, add_header_b)

/* The newest visible word called s (any case), into hd; -1 if none */
FAR_WRAPPER int16_t find(const char *s, uint8_t len)
{
    if (len > NAMEMAX)
        return -1;
    for (uint8_t k = 0; k < len; k++) {
        uint8_t c = (uint8_t)s[k];
        hname[k] = (char)(c >= 'A' && c <= 'Z' ? c + 32 : c);
    }
    int16_t i = r_find(len);
    if (i >= 0)
        hdr_get((uint16_t)i);
    return i;
}

/* A new word; returns its index. Names are kept as given (WORDS shows
   them so) and compared without case. */
FAR_WRAPPER uint16_t add_header(const char *s, uint8_t len, uint16_t xt, uint8_t flags,
                                uint16_t val, uint8_t ilen)
{
    if (len > NAMEMAX)
        f_abort(ERR_NAMELONG);
    for (uint8_t k = 0; k < len; k++)
        hname[k] = s[k];
    return b18_add_header(len, xt, flags, val, ilen);
}

/* ---- into bank 2 ----------------------------------------------------------- */

FAR_WRAPPER void words_far(void) { FARV(SYS2_BANK, words()); }
FAR_WRAPPER void init_far(void) { FARV(SYS2_BANK, sys_init()); }
FAR_WRAPPER void on_error_far(void) { FARV(SYS2_BANK, on_error()); }
/* ---- into bank 4, and bank 1's helpers for it: FAR_STUB, 6 bytes each */
FARV_STUB(sys4_far, (uint8_t id), (id), SYS4_BANK, sys_dispatch4)
FARV_STUB(sys5_far, (uint8_t id), (id), SYS5_BANK, sys_dispatch5)
FARV_STUB(sys6_far, (uint8_t id), (id), SYS6_BANK, sys_dispatch6)
FARV_STUB(sys8_far, (uint8_t id), (id), SYS8_BANK, sys_dispatch8)
FARV_STUB(sys9_far, (uint8_t id), (id), SYS9_BANK, sys_dispatch9)
FARV_STUB(sys11_far, (uint8_t id), (id), SYS11_BANK, sys_dispatch11)
void turtle_resize(void); /* sys11.c */
FARV_STUB(b11_turtle_resize, (void), (), SYS11_BANK, turtle_resize)
FARV_STUB(sys16_far, (uint8_t id), (id), SYS16_BANK, sys_dispatch16)
FAR_STUB(int, b14_ed_op, (uint8_t op, char *p, uint16_t n), (op, p, n), EDIT_BANK_, ed_op)
FARV_STUB(b14_ed_screen, (bool on), (on), EDIT_BANK_, ed_screen)
FARV_STUB(b18_edit_word, (uint8_t id), (id), SYS18_BANK, edit_word) /* EDIT's words (edit18.c) */
void sprite_dispatch9(uint8_t id); /* sprite9.c */
FARV_STUB(sys9s_far, (uint8_t id), (id), SYS9_BANK, sprite_dispatch9)
void sprite_resize(void); /* sys16.c */
FARV_STUB(b16_sprite_resize, (void), (), SYS16_BANK, sprite_resize)
FARV_STUB(b15_gfx_flood, (int16_t x, int16_t y, uint8_t p), (x, y, p), GFX_FILL_BANK, gfx_flood)
FAR_STUB(uint8_t, b15_gfx_read, (int16_t x, int16_t y), (x, y), GFX_FILL_BANK, gfx_read)
FARV_STUB(b15_gfx_rect, (int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c), (x0, y0, x1, y1, c),
          GFX_FILL_BANK, gfx_rect)
FARV_STUB(b15_gfx_text, (int16_t x, int16_t y, const char *s, uint8_t n, uint8_t p), (x, y, s, n, p),
          GFX_FILL_BANK, gfx_text)
FARV_STUB(b15_gfx_poly, (uint16_t n, uint8_t p), (n, p), GFX_FILL_BANK, gfx_poly)
FARV_STUB(b17_turtle_swap_in, (uint8_t n), (n), FILES_BANK, turtle_swap_in)
FARV_STUB(b17_turtles_reset, (void), (), FILES_BANK, turtles_reset)
FARV_STUB(b17_turtles_home_all, (void), (), FILES_BANK, turtles_home_all)
void tm_set(int32_t vx, int32_t vy, int32_t s, bool follow); /* tmotion.c */
int32_t tm_get(uint8_t k);
void tm_op(uint8_t op);
void tm_trails(void);
FARV_STUB(b16_tm_set, (int32_t vx, int32_t vy, int32_t s, bool f), (vx, vy, s, f), SYS16_BANK, tm_set)
FAR_STUB(int32_t, b16_tm_get, (uint8_t k), (k), SYS16_BANK, tm_get)
void turtle_word13(uint8_t id); /* turtle13.c */
FARV_STUB(b13_turtle_word, (uint8_t id), (id), HIRES_BANK, turtle_word13)
void gfx_word13(uint8_t id); /* gfx13.c */
FARV_STUB(b13_gfx_word, (uint8_t id), (id), HIRES_BANK, gfx_word13)
void dos_word(uint8_t id); /* dos17.c */
FARV_STUB(b17_dos_word, (uint8_t id), (id), FILES_BANK, dos_word)
FARV_STUB(b17_far_back, (uint8_t hb, uint16_t ho), (hb, ho), FILES_BANK, far_back)
FARV_STUB(b16_tm, (uint8_t op), (op), SYS16_BANK, tm_op)
FARV_STUB(forth_trails, (void), (), SYS16_BANK, tm_trails)
FARV_STUB(b11_turtle_aim_xy, (int32_t s), (s), SYS11_BANK, turtle_aim_xy)
FARV_STUB(b7_turtle_trail_line, (int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c), (x0, y0, x1, y1, c),
          VOICE_BANK, turtle_trail_line)

/* at the end: the turtle's sprites put away; if a word put the 60 Hz
   tasks in (x16-kit/vsync), the
   mouse's pointer hidden (as x16-kit/input's mouse_off, which is in
   bank 6), every sound stopped (QUIET) and the KERNAL's interrupt
   handler put back, so nothing drones on after Forth */
static void stop_tasks(void)
{
    if (sprites_up)
        sprite_shutdown(); /* x16-kit/sprite: every sprite hidden, sprites off */
    if (vs_on) {
        if (ms_on) {
            ms_on = 0;
            cx16_k_mouse_config(0, 0, 0);
        }
        sys8_far(X_QUIET);
        vs_remove();
    }
}
/* the sound engines in bank 7 (fsys.h): 6 resident bytes each */
FARV_STUB(b7_voice_wave, (uint8_t v, uint8_t w, uint8_t n), (v, w, n), VOICE_BANK, voice_wave)
FARV_STUB(b7_voice_pan, (uint8_t v, uint8_t p), (v, p), VOICE_BANK, voice_pan)
FARV_STUB(b7_voice_shape, (uint8_t v, uint8_t p, uint8_t s, uint16_t a, uint16_t d, uint16_t r),
          (v, p, s, a, d, r), VOICE_BANK, voice_shape)
FARV_STUB(b7_voice_start, (uint8_t v, uint16_t f, uint16_t t), (v, f, t), VOICE_BANK, voice_start)
FARV_STUB(b7_voice_release, (uint8_t v), (v), VOICE_BANK, voice_release)
FAR_STUB(bool, b7_voice_busy, (uint8_t v), (v), VOICE_BANK, voice_busy)
FAR_STUB(uint8_t, b7_voice_level, (uint8_t v), (v), VOICE_BANK, voice_level)
FARV_STUB(b7_psgv_quiet, (void), (), VOICE_BANK, psgv_quiet)
FAR_STUB(bool, b7_psgv_any, (void), (), VOICE_BANK, psgv_any)
FARV_STUB(b7_fmv_instrument, (uint8_t c, uint8_t p), (c, p), VOICE_BANK, fmv_instrument)
FARV_STUB(b7_fmv_own_load, (uint8_t c), (c), VOICE_BANK, fmv_own_load)
FARV_STUB(b7_fmv_volume, (uint8_t c, uint8_t v), (c, v), VOICE_BANK, fmv_volume)
FARV_STUB(b7_fmv_pan, (uint8_t c, uint8_t p), (c, p), VOICE_BANK, fmv_pan)
FARV_STUB(b7_fmv_start, (uint8_t c, uint8_t m, uint8_t f, uint16_t t), (c, m, f, t), VOICE_BANK,
          fmv_start)
FARV_STUB(b7_fmv_release, (uint8_t c), (c), VOICE_BANK, fmv_release)
FAR_STUB(bool, b7_fmv_busy, (uint8_t c), (c), VOICE_BANK, fmv_busy)
FAR_STUB(uint8_t, b7_fmv_level, (uint8_t c), (c), VOICE_BANK, fmv_level)
FARV_STUB(b7_fmv_quiet, (void), (), VOICE_BANK, fmv_quiet)
FAR_STUB(bool, b7_fmv_any, (void), (), VOICE_BANK, fmv_any)
FARV_STUB(b7_fmv_lfo, (uint8_t o, uint8_t a, uint8_t b), (o, a, b), VOICE_BANK, fmv_lfo)
FAR_STUB(bool, b7_song_drums, (void), (), VOICE_BANK, song_drums)
/* x16-kit/turtle's lines past the edges, in bank 7 (turtle_config.h) */
FARV_STUB(b7_turtle_edge_line, (int16_t a, int16_t b, int16_t c, int16_t d, uint8_t k, uint8_t h),
          (a, b, c, d, k, h), VOICE_BANK, turtle_edge_line)
FARV_STUB(b7_song_levels, (void), (), VOICE_BANK, song_levels)
FAR_STUB(bool, b7_song_drum_map, (uint8_t g, uint8_t v, uint8_t l, uint8_t h), (g, v, l, h),
         VOICE_BANK, song_drum_map)
/* x16-kit/song's player in bank 10, from the song words (fsys.h) */
FAR_STUB(uint8_t, b10_song_find, (const char *s, uint8_t n), (s, n), SONG_PLAYER_BANK, song_find)
FAR_STUB(const char *, b10_song_name, (uint8_t p), (p), SONG_PLAYER_BANK, song_name)
FAR_STUB(uint8_t, b10_song_begin,
         (const char *s, uint8_t n, uint8_t t, uint8_t st, bool w, const uint8_t *nd),
         (s, n, t, st, w, nd), SONG_PLAYER_BANK, song_begin)
FARV_STUB(b10_song_voice, (uint8_t t, uint8_t v), (t, v), SONG_PLAYER_BANK, song_voice)
FARV_STUB(b10_song_step, (uint8_t t, uint8_t l, uint8_t h, uint8_t d), (t, l, h, d),
          SONG_PLAYER_BANK, song_step)
FARV_STUB(b10_song_end, (void), (), SONG_PLAYER_BANK, song_end)
FARV_STUB(b10_song_erase, (uint8_t p), (p), SONG_PLAYER_BANK, song_erase)
FARV_STUB(b10_song_pool, (const uint8_t *l, uint8_t n), (l, n), SONG_PLAYER_BANK, song_pool)
FARV_STUB(b10_song_play, (const uint8_t *l, uint8_t n, bool o), (l, n, o), SONG_PLAYER_BANK,
          song_play)
FARV_STUB(b10_song_stop, (void), (), SONG_PLAYER_BANK, song_stop)
FARV_STUB(b10_song_tempo, (uint16_t b), (b), SONG_PLAYER_BANK, song_tempo)
FARV_STUB(b10_song_mute, (uint8_t v, bool m), (v, m), SONG_PLAYER_BANK, song_mute)
FARV_STUB(b10_song_next, (void), (), SONG_PLAYER_BANK, song_next)
FARV_STUB(b10_song_fade, (uint16_t t), (t), SONG_PLAYER_BANK, song_fade)
FAR_STUB(uint8_t, b10_song_current, (void), (), SONG_PLAYER_BANK, song_current)
FAR_STUB(uint8_t, b10_song_beat, (void), (), SONG_PLAYER_BANK, song_beat)
#if defined(FORTH_TEST_FILE)
/* and the voices' checksum (psg_config.h) into bank 8's register reads */
FARV_STUB(b8_snd_sum_regs, (uint8_t v, uint8_t f, uint8_t n), (v, f, n), SYS8_BANK, snd_sum_regs)
#endif
FAR_STUB(uint8_t, b5_file_refill, (void), (), SYS5_BANK, file_refill)
FAR_STUB(uint8_t, b5_file_restore, (uint32_t pos), (pos), SYS5_BANK, file_restore)
FARV_STUB(sys2_far, (uint8_t id), (id), SYS2_BANK, sys_dispatch2)
FARV_STUB(b1_c8, (uint8_t b), (b), SYS_BANK, c8)
FARV_STUB(b1_c_lit, (uint16_t v), (v), SYS_BANK, c_lit)
FARV_STUB(b1_c_call, (uint16_t xt), (xt), SYS_BANK, c_call)
FARV_STUB(b1_pk_clear, (void), (), SYS_BANK, pk_clear)
FAR_STUB(uint8_t, b1_need_name, (const char **s), (s), SYS_BANK, need_name)
FAR_STUB(uint8_t, b1_parse_to, (char delim, const char **s), (delim, s), SYS_BANK, parse_to)
FARV_STUB(b1_code_room, (uint16_t room), (room), SYS_BANK, code_room)
FARV_STUB(b1_undefined, (const char *s, uint8_t len), (s, len), SYS_BANK, undefined)
FARV_STUB(b1_c_word, (void), (), SYS_BANK, c_word)

/* ---- into bank 3: a word written in C, run from the interpreter */
FAR_WRAPPER void sys3_far(uint8_t id) { FARV(SYS3_BANK, sys_dispatch3(id)); }

/* a cell of data space (or ordinary RAM) */
uint16_t d_peek16(uint16_t a) { return d_peek(a) | (uint16_t)d_peek(a + 1) << 8; }

/* the data stack, from C (X is in f_dsp while C runs). push, pop and
   data_take are kept out of line: link-time optimisation would copy
   them into every caller in banks 1-4, where room is short. */
__attribute__((noinline)) void push(uint16_t v)
{
    uint8_t x = f_dsp - 2;
    if (x < DS_LOW)
        f_abort(ERR_DSOVER);
    *(uint16_t *)(uintptr_t)x = v;
    f_dsp = x;
}

__attribute__((noinline)) uint16_t pop(void)
{
    uint8_t x = f_dsp;
    if (x > DSP0 - 2)
        f_abort(ERR_DSUNDER);
    f_dsp = x + 2;
    return *(uint16_t *)(uintptr_t)x;
}

/* n bytes of data space */
__attribute__((noinline)) uint16_t data_take(uint16_t n)
{
    uint16_t a = dp;
    if ((uint32_t)dp + n > DP_TOP)
        f_abort(ERR_DATAFULL);
    dp += n;
    return a;
}

static void say(const char *s)
{
    while (*s)
        f_putc((uint8_t)*s++);
}

/* One line into tib, from the open input channel. Returns 0 at the end
   of the input with nothing read. Only the test file has an end: READST
   must be read straight after CHRIN (printing in between resets it),
   and isn't read for the keyboard at all, which doesn't set it: it
   still holds the $40 (end of file) that LOAD"FORTH.PRG" left, and
   every line typed then came back empty. */
uint8_t at_eof; /* (edit_config.h: the test build types EDIT's keys from TEST.IN too) */

static uint8_t read_line(void)
{
    uint8_t c;
    tlen = 0;
    if (at_eof)
        return 0;
    for (;;) {
        c = cbm_k_chrin();
#if defined(FORTH_TEST_FILE)
        if (cbm_k_readst() & 0x40)
            at_eof = 1;
#endif
        if (c == 13 || c == 10)
            return 1;
        if (tlen < TIBMAX - 1)
            tib[tlen++] = (char)c;
        if (at_eof)
            return 1;
    }
}

/* REFILL: the next line of the input into tib, from where main reads
   them (the test file, or the keyboard). 0 at the end of the input, and
   always for a string being EVALUATEd (src_id -1). */
uint16_t src_id; /* SOURCE-ID: 0 the user's input, -1 a string */
uint16_t src_addr; /* EVALUATE's string, which SOURCE gives (tib holds a copy) */

uint8_t refill(void)
{
    uint8_t r;
    if (src_id == 0xFFFF)
        return 0;
    if (src_id)
        return b5_file_refill(); /* a file being included */
#if defined(FORTH_TEST_FILE)
    cbm_k_chkin(2);
    r = read_line();
    cbm_k_clrch(); /* print to the screen again */
#else
    user_line(); /* (fcon.c: the console's line editor) */
    r = 1;
#endif
    tin = 0;
    return r;
}

int main(void)
{
    uint8_t r;
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
    bank_init();        /* the bank allocator (fbank.c) */
    forth_con_init();   /* x16-kit/console: Forth's screen from here (fcon.c) */
    if (!bank_load("FORTH.BNK", 8, 1, NBANKS, "FO")) {
        say("Can't load FORTH.BNK\r");
        return 1;
    }
    f_dsp = DSP0;
    init_far();
#if defined(FORTH_TEST_FILE)
    cbm_k_setnam("TEST.IN");
    cbm_k_setlfs(2, 8, 2);
    if (cbm_k_open() || cbm_k_chkin(2)) {
        say("Can't open TEST.IN\r");
        return 1;
    }
    emutest_begin();
    while (!bye_flag && (forth_trail_any ? forth_trails() : (void)0, read_line())) {
        cbm_k_clrch(); /* print to the screen, not the file */
        r = f_guard(interp_line);
        if (r)
            on_error_far();
        cbm_k_chkin(2);
    }
    cbm_k_clrch();
    cbm_k_close(2);
    stop_tasks();
    emutest_ran();
    emutest_report();
    emutest_end();
#else
    say("X16 Forth prototype\r");
    while (!bye_flag) {
        con_more_end();
        user_line(); /* the console's line editor (trails drawn as it waits) */
        r = f_guard(interp_line);
        if (r)
            on_error_far();
        else if (!bye_flag)
            say("ok\r");
    }
    stop_tasks();
    cx16_k_screen_mode_set(0); /* the KERNAL's screen back, cleared */
    cbm_k_chrout(0x93);
#endif
    return 0;
}
