/* main.c — the Forth prototype's resident part: loads the banks, keeps
   the word headers, reads lines, and the helpers that reach other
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
#include "fsys.h"

uint16_t h_xt[MAXW], h_val[MAXW], h_name[MAXW];
uint8_t h_flags[MAXW], h_ilen[MAXW];
char names[NAMES];
char tib[TIBMAX];
uint8_t tlen;
uint8_t bye_flag;
char err_name[32];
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

FAR_WRAPPER uint8_t d_peek(uint16_t a)
{
    return a >= 0xA000 ? cb_peek(DATA_BANK, a) : *(volatile uint8_t *)a;
}

FAR_WRAPPER void d_poke(uint16_t a, uint8_t v)
{
    if (a >= 0xA000)
        cb_poke(DATA_BANK, a, v);
    else
        *(volatile uint8_t *)a = v;
}

/* ---- the headers: resident, as both system banks use them ---------------- */

static uint8_t lower(uint8_t c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

int16_t find(const char *s, uint8_t len)
{
    int16_t i;
    for (i = (int16_t)nwords - 1; i >= 0; i--) {
        const char *n = &names[h_name[i]];
        uint8_t k;
        if ((h_flags[i] & F_HIDDEN) || (uint8_t)n[0] != len)
            continue;
        for (k = 0; k < len; k++)
            if (lower((uint8_t)n[k + 1]) != lower((uint8_t)s[k]))
                break;
        if (k == len)
            return i;
    }
    return -1;
}

uint16_t add_header(const char *s, uint8_t len, uint16_t xt, uint8_t flags,
                    uint16_t val, uint8_t ilen)
{
    uint8_t k;
    if (nwords >= MAXW || nnames + len + 1 > NAMES)
        f_abort(ERR_DICTFULL);
    h_name[nwords] = nnames;
    names[nnames++] = (char)len;
    for (k = 0; k < len; k++)
        names[nnames++] = s[k];
    h_xt[nwords] = xt;
    h_flags[nwords] = flags;
    h_val[nwords] = val;
    h_ilen[nwords] = ilen;
    return nwords++;
}

/* ---- into bank 2 ----------------------------------------------------------- */

FAR_WRAPPER void print_n_far(int32_t v) { FARV(SYS2_BANK, print_n(v)); }
FAR_WRAPPER void print_u_far(uint32_t u) { FARV(SYS2_BANK, print_u32(u, 0)); }
FAR_WRAPPER void words_far(void) { FARV(SYS2_BANK, words()); }
FAR_WRAPPER void init_far(void) { FARV(SYS2_BANK, sys_init()); }
FAR_WRAPPER void on_error_far(void) { FARV(SYS2_BANK, on_error()); }
/* ---- into bank 3: a word written in C, run from the interpreter */
FAR_WRAPPER void sys3_far(uint8_t id) { FARV(SYS3_BANK, sys_dispatch3(id)); }

/* the data stack, from C (X is in f_dsp while C runs) */
void push(uint16_t v)
{
    uint8_t x = f_dsp - 2;
    if (x < DS_LOW)
        f_abort(ERR_DSOVER);
    *(uint16_t *)(uintptr_t)x = v;
    f_dsp = x;
}

uint16_t pop(void)
{
    uint8_t x = f_dsp;
    if (x > DSP0 - 2)
        f_abort(ERR_DSUNDER);
    f_dsp = x + 2;
    return *(uint16_t *)(uintptr_t)x;
}

/* n bytes of data space */
uint16_t data_take(uint16_t n)
{
    uint16_t a = dp;
    if ((uint32_t)dp + n > DATA_END)
        f_abort(ERR_DATAFULL);
    dp += n;
    return a;
}

static void say(const char *s)
{
    while (*s)
        cbm_k_chrout((uint8_t)*s++);
}

/* One line into tib, from the open input channel. Returns 0 at the end
   of the input with nothing read. READST must be read straight after
   CHRIN: printing in between resets it. */
static uint8_t at_eof;

static uint8_t read_line(void)
{
    uint8_t c;
    tlen = 0;
    if (at_eof)
        return 0;
    for (;;) {
        c = cbm_k_chrin();
        if (cbm_k_readst() & 0x40)
            at_eof = 1;
        if (c == 13 || c == 10)
            return 1;
        if (tlen < TIBMAX - 1)
            tib[tlen++] = (char)c;
        if (at_eof)
            return 1;
    }
}

int main(void)
{
    uint8_t r;
    emutest_fill();
    cbm_k_chrout(0x0F); /* ISO mode: plain ASCII */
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
    while (!bye_flag && read_line()) {
        cbm_k_clrch(); /* print to the screen, not the file */
        r = f_guard(interp_line);
        if (r)
            on_error_far();
        cbm_k_chkin(2);
    }
    cbm_k_clrch();
    cbm_k_close(2);
    emutest_ran();
    emutest_report();
    emutest_end();
#else
    say("X16 Forth prototype\r");
    while (!bye_flag) {
        read_line(); /* the screen editor's line, from the keyboard */
        cbm_k_chrout(' ');
        r = f_guard(interp_line);
        if (r)
            on_error_far();
        else if (!bye_flag)
            say("ok\r");
    }
#endif
    return 0;
}
