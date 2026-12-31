/* fmain.c — FORTH.PRG's program, resident (the core is fcore.c's; phase
   4, 2026-12-29: split, so X16 Logo can link the core with its own
   program): loading the banks, the prompt's loop, reading lines
   (forth_read_line), the fast area, the stubs into the X16 words' banks
   and their engines, and putting the 60 Hz tasks away at the end.

   FORTH_TEST_FILE: read TEST.IN from the card instead of the keyboard,
   with emutest.h's markers, for the emulator tests and benchmarks. */
#include <string.h>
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

/* FAST's 8 KB of ordinary RAM (fsys.h) */
uint8_t fast_mem[FAST_SIZE];
#if defined(FORTH_DATA_LOW)
uint8_t data_low[8192];
#endif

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

/* the interpreter's X16 word (sys.c): into its bank by its number, as
   fx16.s's f_x16 does for compiled code */
void forth_x16_word(uint8_t id)
{
    if (id >= X11_FIRST)
        sys11_far(id);
    else if (id >= XS_FIRST)
        sys16_far(id);
    else if (id >= X9_FIRST)
        sys9_far(id);
    else if (id >= X8_FIRST)
        sys8_far(id);
    else
        sys6_far(id);
}

/* FORTH.PRG's Forth source compiled at start-up, after the core's:
   EDIT and the file system's parsing words (edit18.c, in bank 9), and
   HELP (edit18.c, in bank 18) */
const struct forth_prelude forth_preludes[] = {{SYS9_BANK, edit_prelude}, {SYS18_BANK, help_prelude}};
const uint8_t forth_npreludes = sizeof forth_preludes / sizeof forth_preludes[0];

/* file names (fsys.h): FORTH.PRG keeps them in resident RAM, which it
   has room for (its C stack is about 10 KB); no folder of its own (its
   CD changes the DOS's) */
char f_namebuf[256];
static char f_path[NFILES][FNAME_MAX + 1];

void fname_keep(uint8_t h, const char *s, uint8_t n)
{
    uint8_t k;
    for (k = 0; k < n; k++)
        f_path[h][k] = s[k];
    f_path[h][n] = 0;
}

uint8_t fname_get(uint8_t h, char *buf)
{
    uint8_t k;
    for (k = 0; f_path[h][k]; k++)
        buf[k] = f_path[h][k];
    buf[k] = 0;
    return k;
}

uint8_t fname_prefix(char *dst)
{
    (void)dst;
    return 0;
}

/* the next line into tib (fcore.c's refill): the test file's, or the
   console's line editor's (fcon.c) */
uint8_t forth_read_line(void)
{
#if defined(FORTH_TEST_FILE)
    cbm_k_chkin(2);
    uint8_t r = read_line();
    cbm_k_clrch(); /* print to the screen again */
    return r;
#else
    user_line();
    return 1;
#endif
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
    forth_stop_on(); /* the STOP key (resident.s r_keyhdl) */
#if defined(FORTH_TEST_FILE)
    cbm_k_setnam("TEST.IN");
    cbm_k_setlfs(2, 8, 2);
    if (cbm_k_open() || cbm_k_chkin(2)) {
        say("Can't open TEST.IN\r");
        return 1;
    }
    emutest_begin();
    /* A file starting with the line "\ @@lines" (tools/check_forth_guide.py)
       gets each line's output ended as at the prompt, where "ok" and a
       new line follow it: a CR after any line that left the cursor
       mid-row. The tests (forth/tests) don't, their output joined. */
    uint8_t lines_mode = 0;
    while (!bye_flag && (forth_trail_any ? forth_trails() : (void)0, read_line())) {
        cbm_k_clrch(); /* print to the screen, not the file */
        if (tlen == 9 && !memcmp(tib, "\\ @@lines", 9))
            lines_mode = 1;
        con_more_end(); /* MORE pages up to the next line, as to a prompt */
        forth_stop_clear();
        r = f_guard(interp_line);
        if (r) {
            on_error_far();
            /* a marker line for tools/check_forth_guide.py: an error
               here (emutest.sh, the tests' runner, leaves such @@ lines
               out; the guide's checker finds it anywhere in a line) */
            if (r != ERR_QUIT)
                say("@@error@@\r");
        }
        if (lines_mode) {
            uint8_t x, y;
            con_cursor(&x, &y);
            if (x)
                say("\r");
        }
        cbm_k_chkin(2);
    }
    cbm_k_clrch();
    cbm_k_close(2);
    /* the last frame, for emushot.sh's -gif (the guide's pictures,
       tools/check_forth_guide.py): in a guide's session (lines_mode)
       before @@RAN@@ and the stack report are printed, so they aren't in
       the picture; else after, so benchmarks don't time the wait */
    if (lines_mode)
        emutest_frame();
    stop_tasks();
    forth_stop_off();
    emutest_ran();
    emutest_report();
    if (!lines_mode)
        emutest_frame();
    emutest_end();
#else
    say("X16 Forth prototype\r");
    while (!bye_flag) {
        con_more_end();
        user_line(); /* the console's line editor (trails drawn as it waits) */
        forth_stop_clear(); /* (a Ctrl+C while typing) */
        r = f_guard(interp_line);
        if (r)
            on_error_far();
        else if (!bye_flag)
            say("ok\r");
    }
    stop_tasks();
    forth_stop_off();
    cx16_k_screen_mode_set(0); /* the KERNAL's screen back, cleared */
    cbm_k_chrout(0x93);
#endif
    return 0;
}
