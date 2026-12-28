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
#include "fsys.h"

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

/* ---- the headers: in their own banks, HDR_BANK and NAME_BANK ---------------

   The table lives in banks HDR_BANK and NAME_BANK, so it takes no
   resident RAM. Only these routines map that bank; they are resident
   because the callers run in banks 1-4, and each puts the caller's bank
   back before returning. A name passed in may be in the caller's bank
   (bank 2's start-up table), so it is copied to hname first, while that
   bank is still mapped. Results come back in resident variables: hd for
   a word's fields, hname for its name. They call no bank, so they
   aren't in banks_config.py's ALLOWED. */

/* Two banks: the fields in HDR_BANK (struct htab), the names in
   NAME_BANK (each its length, then its characters). find switches
   between them for each word it looks at: a few cycles, and only while
   compiling. */
struct htab {
    uint16_t xt[MAXW], val[MAXW], name[MAXW]; /* name: offset in the names */
    uint8_t flags[MAXW], ilen[MAXW];
};
#define HT ((struct htab *)0xA000)
#define HN ((char *)0xA000)
_Static_assert(sizeof(struct htab) <= CODE_END - 0xA000, "the header fields don't fit a bank");

struct hdr hd;
char hname[NAMEMAX + 1];

static uint8_t lower(uint8_t c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

/* copy a name into hname (the caller's bank is still mapped) */
static void take_name(const char *s, uint8_t len)
{
    uint8_t k;
    for (k = 0; k < len; k++)
        hname[k] = (char)lower((uint8_t)s[k]);
}

/* word i's fields into hd (HDR_BANK is mapped) */
static void fill_hd(uint16_t i)
{
    hd.xt = HT->xt[i];
    hd.val = HT->val[i];
    hd.flags = HT->flags[i];
    hd.ilen = HT->ilen[i];
}

/* The newest visible word called s (any case), into hd; -1 if none */
FAR_WRAPPER int16_t find(const char *s, uint8_t len)
{
    uint8_t old = RAM_BANK;
    int16_t i;
    if (len > NAMEMAX)
        return -1;
    take_name(s, len);
    for (i = (int16_t)nwords - 1; i >= 0; i--) {
        const char *n;
        uint8_t k;
        RAM_BANK = HDR_BANK;
        if (HT->flags[i] & F_HIDDEN)
            continue;
        n = &HN[HT->name[i]];
        RAM_BANK = NAME_BANK;
        if ((uint8_t)n[0] != len)
            continue;
        for (k = 0; k < len; k++)
            if (lower((uint8_t)n[k + 1]) != (uint8_t)hname[k])
                break;
        if (k == len) {
            RAM_BANK = HDR_BANK;
            fill_hd((uint16_t)i);
            break;
        }
    }
    RAM_BANK = old;
    return i;
}

/* A new word; returns its index. Names are kept as given (WORDS shows
   them so) and compared without case. */
FAR_WRAPPER uint16_t add_header(const char *s, uint8_t len, uint16_t xt, uint8_t flags,
                                uint16_t val, uint8_t ilen)
{
    uint8_t old = RAM_BANK, k;
    if (len > NAMEMAX)
        f_abort(ERR_NAMELONG);
    if (nwords >= MAXW || nnames + len + 1 > NAMES)
        f_abort(ERR_DICTFULL);
    for (k = 0; k < len; k++)
        hname[k] = s[k];
    RAM_BANK = HDR_BANK;
    HT->name[nwords] = nnames;
    HT->xt[nwords] = xt;
    HT->flags[nwords] = flags;
    HT->val[nwords] = val;
    HT->ilen[nwords] = ilen;
    RAM_BANK = NAME_BANK;
    HN[nnames++] = (char)len;
    for (k = 0; k < len; k++)
        HN[nnames++] = hname[k];
    RAM_BANK = old;
    return nwords++;
}

/* word i's fields into hd */
FAR_WRAPPER void hdr_get(uint16_t i)
{
    uint8_t old = RAM_BANK;
    RAM_BANK = HDR_BANK;
    fill_hd(i);
    RAM_BANK = old;
}

/* word i's flags: set these, then clear those */
FAR_WRAPPER void hdr_flags(uint16_t i, uint8_t set, uint8_t clear)
{
    uint8_t old = RAM_BANK;
    RAM_BANK = HDR_BANK;
    HT->flags[i] = (HT->flags[i] | set) & (uint8_t)~clear;
    RAM_BANK = old;
}

/* word i's name into hname (not 0-terminated); returns its length, or
   0 for a hidden word */
FAR_WRAPPER uint8_t hdr_name(uint16_t i)
{
    uint8_t old = RAM_BANK, len = 0, k;
    const char *n;
    RAM_BANK = HDR_BANK;
    if (!(HT->flags[i] & F_HIDDEN)) {
        n = &HN[HT->name[i]];
        RAM_BANK = NAME_BANK;
        len = (uint8_t)n[0];
        for (k = 0; k < len; k++)
            hname[k] = n[k + 1];
    }
    RAM_BANK = old;
    return len;
}

/* ---- into bank 2 ----------------------------------------------------------- */

FAR_WRAPPER void words_far(void) { FARV(SYS2_BANK, words()); }
FAR_WRAPPER void init_far(void) { FARV(SYS2_BANK, sys_init()); }
FAR_WRAPPER void on_error_far(void) { FARV(SYS2_BANK, on_error()); }
/* ---- into bank 4, and bank 1's helpers for it: FAR_STUB, 6 bytes each */
FARV_STUB(sys4_far, (uint8_t id), (id), SYS4_BANK, sys_dispatch4)
FARV_STUB(sys5_far, (uint8_t id), (id), SYS5_BANK, sys_dispatch5)
FARV_STUB(sys6_far, (uint8_t id), (id), SYS6_BANK, sys_dispatch6)
FARV_STUB(sys7_far, (uint8_t id), (id), SYS7_BANK, sys_dispatch7)
FARV_STUB(sys8_far, (uint8_t id), (id), SYS8_BANK, sys_dispatch8)

/* at the end: if a sound word put the 60 Hz tasks in (x16-kit/vsync),
   every sound stopped (QUIET) and the KERNAL's interrupt handler put
   back, so nothing drones on after Forth */
static void stop_sound(void)
{
    if (vs_on) {
        sys7_far(X_QUIET);
        vs_remove();
    }
}
/* PIXEL: the kit's gfx_read is a fill helper, in its fill bank */
FAR_STUB(uint8_t, b7_gfx_read, (int16_t x, int16_t y), (x, y), GFX_FILL_BANK, gfx_read)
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
    if ((uint32_t)dp + n > DATA_TOP)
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
   of the input with nothing read. Only the test file has an end: READST
   must be read straight after CHRIN (printing in between resets it),
   and isn't read for the keyboard at all, which doesn't set it: it
   still holds the $40 (end of file) that LOAD"FORTH.PRG" left, and
   every line typed then came back empty. */
static uint8_t at_eof;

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
    r = read_line();
    cbm_k_chrout(' ');
#endif
    tin = 0;
    return r;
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
    stop_sound();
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
    stop_sound();
#endif
    return 0;
}
