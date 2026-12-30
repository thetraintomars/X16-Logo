/* fcon.c — X16 Forth's side of x16-kit/console (Tim, 2026-12-29: Logo's
   console, its modern line editor and history, not the KERNAL's screen
   editor). Resident. Every character Forth prints comes through f_putc
   (EMIT, TYPE, the words' messages): a CR is a new line, $93 (PAGE)
   clears the text window, other control codes are dropped, the rest
   are printed, paged after MORE (x16-kit/console). In the test build each byte also goes through the KERNAL's
   CHROUT, as all Forth's output did before, so x16emu -echo shows the
   tests what Forth printed (a dummy file for it, as Logo's test build
   has, took a drive channel the file tests need). The prompt reads its lines with
   con_readline (user_line); the history is the last HIST_N lines,
   newest last, in bank HIST_BANK; while the line is typed the moving
   turtles' trails are drawn (forth_con_frame).

   The screens (sys6.c): text alone, 80 x 60 (the start, TEXTSCREEN);
   LORES puts the text in a strip of 5 rows under the picture, 40 x 30,
   HIRES of 10, 80 x 60 (SPLITSCREEN, FULLSCREEN: Logo's). */
#include <cbm.h>
#include <cx16.h>
#include <stdint.h>

#include "console.h"
#include "forth.h"
#include "fsys.h"

#define HIST_N 32       /* lines kept */
#define HIST_LEN 160    /* = TIBMAX: a line's slot, its length first */

__attribute__((noinline)) void f_putc(uint8_t c)
{
#if defined(FORTH_TEST_FILE)
    cbm_k_chrout(c); /* the KERNAL's too, for x16emu -echo (as before) */
#endif
    if (c == 0x0D)
        con_putc('\n');
    else if (c == 0x93)
        con_clear_text(); /* PAGE */
    else if ((c >= 0x20 && c < 0x7F) || c >= 0xA0)
        con_putc((char)c);
    /* MORE's question answered Q, Esc or Ctrl+C: the rest of the output
       is dropped, and the program stops as for the STOP key (forth.h) */
    if (con_more_stopped())
        f_lim = 0xFF;
}

#if defined(FORTH_TEST_FILE)
/* console_config.h's CON_GETIN in the test build: TEST.IN's next byte
   (file 2); at its end Ctrl+C, which stops MORE */
extern uint8_t at_eof; /* main.c */
uint8_t forth_test_getin(void)
{
    if (at_eof)
        return 0x03;
    cbm_k_chkin(2);
    uint8_t c = cbm_k_chrin();
    if (cbm_k_readst() & 0x40)
        at_eof = 1;
    cbm_k_clrch();
    return c;
}
#endif

void forth_con_frame(void)
{
    if (forth_trail_any)
        forth_trails();
    uint8_t t = (uint8_t)cx16_k_rdtim(); /* the next tick */
    while ((uint8_t)cx16_k_rdtim() == t)
        ;
}

/* the history: slot k at k * HIST_LEN in bank hist_bank (the
   allocator's, at the start; 0: none, no history); hist_new the next
   slot to write, hist_n how many are kept */
static uint8_t hist_bank, hist_new, hist_n;
#define HIST_BANK hist_bank

static void hist_add(const char *s, uint8_t n)
{
    if (!n || !hist_bank)
        return;
    if (hist_n) { /* not a repeat of the last */
        uint16_t last = (uint16_t)(0xA000 + ((hist_new + HIST_N - 1) % HIST_N) * HIST_LEN);
        if (cb_peek(HIST_BANK, last) == n) {
            uint8_t k = 0;
            while (k < n && cb_peek(HIST_BANK, (uint16_t)(last + 1 + k)) == (uint8_t)s[k])
                k++;
            if (k == n)
                return;
        }
    }
    uint16_t a = (uint16_t)(0xA000 + hist_new * HIST_LEN);
    cb_poke(HIST_BANK, a, n);
    for (uint8_t k = 0; k < n; k++)
        cb_poke(HIST_BANK, (uint16_t)(a + 1 + k), (uint8_t)s[k]);
    hist_new = (uint8_t)((hist_new + 1) % HIST_N);
    if (hist_n < HIST_N)
        hist_n++;
}

int forth_history(uint8_t back, char *buf, uint16_t max)
{
    if (back >= hist_n)
        return -1;
    uint16_t a = (uint16_t)(0xA000 + ((hist_new + HIST_N - 1 - back) % HIST_N) * HIST_LEN);
    uint8_t n = cb_peek(HIST_BANK, a);
    if (n >= max)
        n = (uint8_t)(max - 1);
    for (uint8_t k = 0; k < n; k++)
        buf[k] = (char)cb_peek(HIST_BANK, (uint16_t)(a + 1 + k));
    buf[n] = 0;
    return n;
}

/* a line typed at the prompt into tib (STOP: an empty line), kept in
   the history */
__attribute__((noinline)) void user_line(void)
{
    int n = con_readline(tib, TIBMAX);
    tlen = n > 0 ? (uint8_t)n : 0;
    hist_add(tib, tlen);
}

/* the console at the start: the KERNAL's text screen, 80 x 60 */
void forth_con_init(void)
{
    hist_bank = bank_alloc(1);
    cx16_k_screen_mode_set(0);
    con_init();
    con_resize(true);
}

/* EDIT's screen uses the VRAM of Forth's sprite images ($14400-$183FF,
   16 KB): they go to 2 banks from the allocator while it is up, and
   back (x16-kit/edit's EDIT_ON_SCREEN: edit_config.h). No banks free:
   they aren't kept (the editor's text covers them). */
void sprite_save_bank(uint32_t vram, uint8_t bank, uint16_t n);
void sprite_load_bank(uint32_t vram, uint8_t bank, uint16_t from, uint16_t n);
extern uint8_t sprites_up; /* sys16.c */
void forth_park(bool on)
{
    static uint8_t b; /* the 2 banks, while the images are parked */
    if (on) {
        if (sprites_up && !b && (b = bank_alloc(2)) != 0)
            sprite_save_bank(0x14400UL, b, 0x4000);
    } else if (b) { /* (given back even if a word the editor ran reset the sprites) */
        if (sprites_up)
            sprite_load_bank(0x14400UL, b, 0, 0x4000);
        bank_free(b, 2);
        b = 0;
    }
}
