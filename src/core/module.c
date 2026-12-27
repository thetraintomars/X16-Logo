/* module.c — leaving modules out (see module.h). Code bank BANK_MODULES
 * (24, with the drum kit's names): it runs at start-up, and for the
 * module primitives. The primitive table's 4-bit bank field can't name
 * bank 24, so its entries are stubs in bank 15 (modstub.c) that come
 * here through far.c module_op.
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
#pragma clang section text = ".bank24.text" rodata = ".bank24.rodata"
#define BANKDATA __attribute__((section(".bank24.data")))
#else
#define BANKDATA
#include <stdlib.h>
#endif

#include <string.h>

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/module.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "services/motion.h"
#include "services/tiles.h"

#if !defined(HAL_X16)
uint8_t mod_out;
#endif

static const struct module {
    char name[6];
    uint8_t bit;
    uint8_t bank, nbanks;   /* its code banks: bank .. bank + nbanks - 1 */
} mods[] = {
    {"sound", MOD_SOUND, BANK_VOICES, 2},   /* 22 voices, 23 songs (24's drum
                                               names stay: this file is there) */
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

static obj notloaded(void)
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
        p->fn = p_notloaded;   /* modstub.c */
        p->bank = BANK_MODSTUB;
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
    /* the name in low RAM: hal_fopen reads it with bank 15 mapped */
    char *name = txt_b;
    memcpy(name, BSTR("LOGO.CFG"), 9);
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

/* ---- LOADMODULE, UNLOADMODULE, MODULES -------------------------------- */

/* the module named by input 0 */
static const struct module *module_arg(void)
{
    obj x = pargs[0];
    if (is_word(x)) {
        char *w = txt_a;   /* golden RAM, 256 bytes */
        uint8_t n = word_text(x, w);
        for (uint8_t i = 0; i < n; ++i)
            if (w[i] >= 'A' && w[i] <= 'Z')
                w[i] = (char)(w[i] + 32);
        w[n] = 0;
        for (uint8_t m = 0; m < NMODS; ++m)
            if (same(w, mods[m].name))
                return &mods[m];
    }
    err_bad_input(x);
}

/* "<prim> can't <what> <name>: <why>" (error 13) */
static NORETURN void cant(const struct module *m, const char *what, const char *why)
{
    err_begin();
    err_code = 13;
    err_prim_name();
    err_str(BSTR(" can't "));
    err_str(what);
    err_str(BSTR(" "));
    err_str(m->name);
    err_str(BSTR(": "));
    err_str(why);
    err_throw();
}

#if defined(HAL_X16)
extern volatile char hal_code_source;   /* x16/system.c: 'C' cartridge */
struct cart_pos {
    uint16_t addr;
    uint8_t bank;
};
uint8_t cart_get24(struct cart_pos *p);   /* cartrom.s: cart_get's copy in this bank */
void bank_put(uint8_t bank, uint16_t at, const void *from, uint16_t n);   /* system.c */
#define CART_HDR_BNK 0xC011   /* LOGO.BNK's place: bank, address, pages (make_cart.py) */

/* Banks first .. first + n - 1 again as LOGO.BNK has them: from the
   file (the current folder: where LOGO.PRG started, unless CD moved),
   or the cartridge's copy. 512 bytes at a time through txt_a and
   txt_b (golden RAM), copied into the bank by bank_put (resident);
   each bank's signature checked before it is copied. */
static bool reload(uint8_t first, uint8_t n)
{
    bool cart = hal_code_source == 'C';
    int8_t h = -1;
    struct cart_pos at = {0xC000, 32};
    if (cart) {
        at.addr = CART_HDR_BNK;
        uint8_t b = cart_get24(&at);
        uint16_t a = cart_get24(&at);
        a |= (uint16_t)cart_get24(&at) << 8;
        uint32_t off = (uint32_t)(first - CODE_BANK0) * 0x2000 + (a - 0xC000);
        at.bank = (uint8_t)(b + (off >> 14));
        at.addr = (uint16_t)(0xC000 + (off & 0x3FFF));
    } else {
        memcpy(txt_b, BSTR("LOGO.BNK"), 9);   /* low RAM: hal_fopen maps bank 15 */
        h = hal_fopen(txt_b, 'r');
        if (h < 0)
            return false;
        if (!hal_fseek(h, (uint32_t)(first - CODE_BANK0) * 0x2000)) {
            hal_fclose(h);
            return false;
        }
    }
    bool ok = true;
    char *buf = txt_a;   /* and txt_b after it: 512 bytes */
    for (uint8_t b = first; ok && b < first + n; ++b)
        for (uint16_t c = 0; c < 0x2000; c += 512) {
            for (uint16_t i = 0; i < 512; ++i) {
                int v = cart ? cart_get24(&at) : hal_fgetc(h);
                if (v < 0) {
                    ok = false;
                    break;
                }
                buf[i] = (char)v;
            }
            if (ok && c == 0x2000 - 512)   /* the signature: "LG", bank, $5A */
                ok = buf[508] == 'L' && buf[509] == 'G' && (uint8_t)buf[510] == b
                     && (uint8_t)buf[511] == 0x5A;
            if (!ok)
                break;
            bank_put(b, c, buf, 512);
        }
    if (h >= 0)
        hal_fclose(h);
    return ok;
}
#else
static bool reload(uint8_t first, uint8_t n) { (void)first, (void)n; return true; }   /* no code banks */
#endif

/* UNLOADMODULE "name: stopped first (its sounds, its moving turtles and
   tiles), then left out as LOGO.CFG would; its banks go to the heap.
   The 640x480 mode can't be left while it is showing. */
static obj unloadmodule(void)
{
    const struct module *m = module_arg();
    if (mod_out & m->bit)
        return NOVALUE;
    if (m->bit == MOD_SOUND)
        sound_stop_all();
    else if (m->bit == MOD_GAMES) {
        motion_stop_all();
        tiles_op(TOP_CLEARTILES);
    } else if (gfx_mode_get() == GFX_HIRES)
        cant(m, BSTR("unload"), BSTR("the screen is 640 by 480 (LORES first)"));
    leave(m);
    return NOVALUE;
}

/* LOADMODULE "name: its banks back from the heap, if nothing lives in
   them (after a collection: the heap fills them last), its code again
   from LOGO.BNK, its primitives back. Its settings start afresh. */
static obj loadmodule(void)
{
    const struct module *m = module_arg();
    uint8_t bit = m->bit;
    if (!(mod_out & bit))
        return NOVALUE;
    uint8_t got = 0;   /* banks taken back so far */
    bool busy = false;
    for (; got < m->nbanks; ++got) {
        uint8_t b = (uint8_t)(m->bank + got);
        if (heap_has_bank(b) && !heap_drop_bank(b)) {
            busy = true;
            break;
        }
    }
    if (busy || !reload(m->bank, m->nbanks)) {
        while (got--)   /* the heap has them again */
            heap_add_bank((uint8_t)(m->bank + got));
        cant(m, BSTR("load"),
             busy ? BSTR("its memory is in use; it loads at start-up unless LOGO.CFG leaves it out")
                  : BSTR("LOGO.BNK isn't in this folder"));
    }
    uint8_t k = 0, j = 0;   /* its saved entries back, the rest kept in order */
    for (; k < nsaved; ++k) {
        if (saved_mod[k] == bit) {
            struct prim *p = &prims[saved_i[k]];
            p->fn = saved_fn[k];
            p->bank = saved_bank[k];
            continue;
        }
        saved_i[j] = saved_i[k];
        saved_fn[j] = saved_fn[k];
        saved_bank[j] = saved_bank[k];
        saved_mod[j++] = saved_mod[k];
    }
    nsaved = j;
    mod_out &= (uint8_t)~bit;
    return NOVALUE;
}

/* MODULES: the modules loaded, as a list of words */
static obj modules(void)
{
    obj l = NIL;
    for (uint8_t m = NMODS; m-- > 0;)
        if (!(mod_out & mods[m].bit)) {
            uint8_t n = (uint8_t)strlen(mods[m].name);
            memcpy(txt_a, mods[m].name, n);   /* low RAM: intern may map a bank */
            gc_protect(&l);
            obj w = intern(txt_a, n);
            gc_unprotect(1);
            l = cons(w, l);
        }
    return l;
}

/* the module primitives, by module.h's MOP_* (far.c module_op, from
   the stubs in modstub.c) */
BANKED_ENTRY obj module_dispatch(uint8_t op)
{
    switch (op) {
    case MOP_NOTLOADED: return notloaded();
    case MOP_LOAD: return loadmodule();
    case MOP_UNLOAD: return unloadmodule();
    default: return modules();
    }
}
