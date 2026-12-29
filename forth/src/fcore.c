/* fcore.c — Forth's core, resident part (phase 4, 2026-12-29: split from
   main.c, so X16 Logo can link the core without FORTH.PRG's program):
   the input buffer, the helpers that reach other banks for the
   interpreter (which runs in a bank and may not switch banks itself),
   the word headers' resident fronts, the stubs into the core's banks
   (1-5, 18), the data stack from C, data space's next bytes, and
   REFILL. The program gives forth_read_line (the next line typed into
   tib: fmain.c's for FORTH.PRG), f_putc and the rest of fsys.h's hooks. */
#include <cbm.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"

char tib[TIBMAX];
uint8_t tlen;
uint8_t bye_flag;
char err_name[32];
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
FARV_STUB(b_far_word, (uint8_t id), (id), FAR_BANK, far_word) /* far17.c */
FARV_STUB(b_far_back, (uint8_t hb, uint16_t ho), (hb, ho), FAR_BANK, far_back)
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
    r = forth_read_line(); /* the program's: the next line typed (or the test's) */
    tin = 0;
    return r;
}
