/* module.c — leaving modules out (see module.h). Code bank BANK_MODULES
 * (15): it runs at start-up, and when a left-out module's primitive is
 * called.
 *
 * Leaving module m out: each of its primitives' table entries (table.c
 * prims, resident) is saved here and pointed at p_notloaded, in this
 * bank, so calling one gives module_missing's error and the evaluator
 * pays nothing for the check; mod_out gets m's bit, which the core's
 * calls into m's banks test (far.c, sound.c, gfx.c, vsync.s); then m's
 * banks go to the heap, as many as it has room for (32 at most). The
 * saved entries are what LOADMODULE will put back.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank15.text" rodata = ".bank15.rodata"
#define BANKDATA __attribute__((section(".bank15.data")))
#else
#define BANKDATA
#include <stdlib.h>
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/module.h"
#include "hal/hal.h"
#include "prims/prims.h"

#if !defined(HAL_X16)
uint8_t mod_out;
#endif

static const struct module {
    char name[6];
    uint8_t bit;
    uint8_t bank, nbanks;   /* its code banks: bank .. bank + nbanks - 1 */
} mods[] = {
    {"sound", MOD_SOUND, BANK_VOICES, 3},   /* 22 voices, 23 songs, 24 drums */
    {"games", MOD_GAMES, BANK_TILES, 1},    /* 16 motion and tiles */
    {"hires", MOD_HIRES, BANK_HIRES, 1},    /* 25 the 640x480 mode */
};
#define NMODS (sizeof mods / sizeof mods[0])

/* The module a table entry belongs to, 0 for the core. The sound
   engine's are VOI (their bank field means 22), the self-moving
   turtles' MOT; the rest are told by their function (by_fn). A control
   primitive's bank field is its variant, so only CTL_NONE counts. */
static const prim_fn by_fn[] = {p_deftile, p_settile, p_tile, p_cleartiles,
                                p_hires, p_sethirescolors, p_setdither};
#define BY_FN_GAMES 4   /* by_fn[0..3] the games module's, the rest hires */

static __attribute__((noinline)) uint8_t module_of(const struct prim *p)
{
    if (p->ctl != CTL_NONE)
        return 0;
    if (p->bank == BANK_PRIM_22)
        return MOD_SOUND;
    if (p->bank == BANK_MOTION_EACH)
        return MOD_GAMES;
    for (uint8_t k = 0; k < sizeof by_fn / sizeof by_fn[0]; ++k)
        if (p->fn == by_fn[k])
            return k < BY_FN_GAMES ? MOD_GAMES : MOD_HIRES;
    return 0;
}

/* The entries of the modules left out, as they were (for LOADMODULE),
   in parallel arrays: cheaper to index than structs on the 6502. 47
   primitives are in modules (2026-12-26). */
#define SAVED_MAX 48
static uint16_t saved_i[SAVED_MAX] BANKDATA;   /* index in prims */
static prim_fn saved_fn[SAVED_MAX] BANKDATA;
static uint8_t saved_bank[SAVED_MAX] BANKDATA, saved_mod[SAVED_MAX] BANKDATA;
static uint8_t nsaved BANKDATA;

static obj p_notloaded(void)
{
    uint8_t k = 0;
    while (k < nsaved && saved_i[k] != cur_prim)
        ++k;
    module_missing(k < nsaved ? saved_mod[k] : 0);
}

/* "<prim> needs the <name> module, which isn't loaded" (error 13, as
   UCBLogo's "I don't know how to": the primitive can't run here) */
BANKED_ENTRY NORETURN void module_missing_impl(uint8_t mod)
{
    err_begin();
    err_code = 13;
    err_prim_name();
    err_str(BSTR(" needs the "));
    for (uint8_t m = 0; m < NMODS; ++m)
        if (mods[m].bit == mod)
            err_str(mods[m].name);
    err_str(BSTR(" module, which isn't loaded"));
    err_throw();
}

/* leave module m out */
static __attribute__((noinline)) void leave(const struct module *m)
{
    uint8_t bit = m->bit;
    if (mod_out & bit)
        return;
    struct prim *p = prims;
    for (uint16_t i = 0; i < nprims; ++i, ++p) {
        if (module_of(p) != bit || nsaved == SAVED_MAX)
            continue;
        uint8_t k = nsaved++;
        saved_i[k] = i;
        saved_fn[k] = p->fn;
        saved_bank[k] = p->bank;
        saved_mod[k] = bit;
        p->fn = p_notloaded;
        p->bank = BANK_MODULES;
    }
    mod_out |= bit;   /* before its banks change: the 60 Hz tasks */
    for (uint8_t b = 0; b < m->nbanks; ++b)
        heap_add_bank((uint8_t)(m->bank + b));   /* false: the heap is full */
}

static bool is_space(char c) { return c == ' ' || c == '\t'; }

/* the next word of line s from *at (lower case, at most 15 characters,
   into w); false at the line's end or a comment */
static bool next_word(const char *s, uint8_t *at, char *w)
{
    uint8_t i = *at, n = 0;
    while (is_space(s[i]))
        ++i;
    if (!s[i] || s[i] == ';')
        return false;
    while (s[i] && !is_space(s[i]) && s[i] != ';') {
        char c = s[i++];
        if (c >= 'A' && c <= 'Z')
            c = (char)(c + 32);
        if (n < 15)
            w[n++] = c;
    }
    w[n] = 0;
    *at = i;
    return true;
}

static bool same(const char *a, const char *b)
{
    while (*a && *a == *b)
        ++a, ++b;
    return *a == *b;
}

BANKED_ENTRY void module_setup_impl(void)
{
#if defined(HAL_X16)
    const char *name = BSTR("LOGO.CFG");
#else
    const char *name = getenv("LOGO_CFG");   /* the tests' (run_tests.sh) */
    if (!name)
        name = "LOGO.CFG";
#endif
    int8_t h = hal_fopen(name, 'r');
    if (h < 0)
        return;   /* no file: everything loaded */
    char w[16];
    uint8_t left = 0;
    for (;;) {
        int n = hal_freadline(h, txt_a, 255);
        if (n < 0)
            break;
        txt_a[n & 0xFF] = 0;
        uint8_t at = 0;
        if (!next_word(txt_a, &at, w))
            continue;   /* empty, or a comment */
        if (!same(w, BSTR("leave"))) {
            con_puts(BSTR("LOGO.CFG: lines start with leave, not "));
            con_puts(w);
            con_puts(BSTR("\n"));
            continue;
        }
        while (next_word(txt_a, &at, w)) {
            uint8_t m = 0;
            while (m < NMODS && !same(w, mods[m].name))
                ++m;
            if (m == NMODS) {
                con_puts(BSTR("LOGO.CFG: no module called "));
                con_puts(w);
                con_puts(BSTR(" (sound, games, hires)\n"));
                continue;
            }
            left |= mods[m].bit;
            leave(&mods[m]);
        }
    }
    hal_fclose(h);
    if (!left)
        return;
    /* say so: a left-out module's primitives give an error */
    con_puts(BSTR("Left out (LOGO.CFG):"));
    for (uint8_t m = 0; m < NMODS; ++m)
        if (left & mods[m].bit) {
            con_puts(BSTR(" "));
            con_puts(mods[m].name);
        }
    con_puts(BSTR("\n"));
}
