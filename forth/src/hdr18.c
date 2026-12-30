/* hdr18.c — the word headers' routines that need not be resident, in
   bank 18 (SYS18_BANK, with EDIT's words; 2026-12-29, room in low RAM
   for Forth inside Logo). main.c's stubs reach them: hdr_get,
   hdr_flags, hdr_name, and add_header's writing after its resident
   front has copied the name into hname. They read and write the header
   banks a byte at a time through the resident cb_peek and cb_poke (each
   maps the bank and puts this one back); find's scan, which must be
   fast, is resident.s's r_find.

   The names' hash, in HASH_BANK: 256 bucket heads (each a word's index,
   $FFFF for none) and each word's next in its bucket, newest first, so
   the newest of two words with one name is found first, as before. A
   word goes to the head of the bucket resident.s's r_hash gives its
   name (the one hash for both sides). When nwords goes down (MARKER, a
   definition taken back) hash_trim moves each head past the words now
   gone, before their places are used again; the links of the words
   left only lead to older words, so they need nothing.

   The table: the fields in HDR_BANK, as struct htab (parallel arrays,
   so r_find reaches a word's flags and name offset by its index), the
   names in NAME_BANK (each its length, then its characters, as given). */
#pragma clang section text = ".fhdr.text" rodata = ".fhdr.rodata"

#include <stddef.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"

struct htab {
    uint16_t xt[MAXW], val[MAXW], name[MAXW]; /* name: offset in the names */
    uint8_t flags[MAXW], ilen[MAXW];
};
_Static_assert(sizeof(struct htab) <= CODE_END - 0xA000, "the header fields don't fit a bank");
/* where field f of word i is, in HDR_BANK (resident.s's r_find has the
   same layout: HT_NAME, HT_FLAGS) */
#define AT8(f, i) ((uint16_t)(0xA000u + offsetof(struct htab, f) + (i)))
#define AT16(f, i) ((uint16_t)(0xA000u + offsetof(struct htab, f) + 2 * (i)))
_Static_assert(offsetof(struct htab, name) == 4 * MAXW && offsetof(struct htab, flags) == 6 * MAXW,
               "resident.s r_find's HT_NAME, HT_FLAGS");

static uint16_t peek16(uint16_t a) { return cb_peek(HDR_BANK, a) | (uint16_t)cb_peek(HDR_BANK, (uint16_t)(a + 1)) << 8; }
static void poke16(uint16_t a, uint16_t v)
{
    cb_poke(HDR_BANK, a, (uint8_t)v);
    cb_poke(HDR_BANK, (uint16_t)(a + 1), (uint8_t)(v >> 8));
}

#define HEAD(b) ((uint16_t)(0xA000u + 2 * (b)))   /* resident.s HASH_HEADS */
#define NEXT(i) ((uint16_t)(0xA200u + 2 * (i)))   /* HASH_NEXT */
#define NONE 0xFFFF
_Static_assert(0x200 + 2 * MAXW <= CODE_END - 0xA000, "the hash doesn't fit its bank");

static uint16_t hpeek(uint16_t a) { return cb_peek(HASH_BANK, a) | (uint16_t)cb_peek(HASH_BANK, (uint16_t)(a + 1)) << 8; }
static void hpoke(uint16_t a, uint16_t v)
{
    cb_poke(HASH_BANK, a, (uint8_t)v);
    cb_poke(HASH_BANK, (uint16_t)(a + 1), (uint8_t)(v >> 8));
}

/* every bucket empty (at the start: the bank holds whatever it held) */
BANKED_ENTRY void hash_init(void)
{
    for (uint16_t b = 0; b < 256; b++)
        hpoke(HEAD(b), NONE);
}

/* each bucket's head past the words forgotten (nwords and up) */
BANKED_ENTRY void hash_trim(void)
{
    for (uint16_t b = 0; b < 256; b++) {
        uint16_t i = hpeek(HEAD(b)), j = i;
        while (j != NONE && j >= nwords)
            j = hpeek(NEXT(j));
        if (j != i)
            hpoke(HEAD(b), j);
    }
}

/* word i's fields into hd */
BANKED_ENTRY void hdr_get_b(uint16_t i)
{
    hd.xt = peek16(AT16(xt, i));
    hd.val = peek16(AT16(val, i));
    hd.flags = cb_peek(HDR_BANK, AT8(flags, i));
    hd.ilen = cb_peek(HDR_BANK, AT8(ilen, i));
}

/* word i's flags: set these, then clear those */
BANKED_ENTRY void hdr_flags_b(uint16_t i, uint8_t set, uint8_t clear)
{
    uint16_t a = AT8(flags, i);
    cb_poke(HDR_BANK, a, (uint8_t)((cb_peek(HDR_BANK, a) | set) & (uint8_t)~clear));
}

/* word i's name into hname (not 0-terminated); returns its length, or
   0 for a hidden word */
BANKED_ENTRY uint8_t hdr_name_b(uint16_t i)
{
    if (cb_peek(HDR_BANK, AT8(flags, i)) & F_HIDDEN)
        return 0;
    uint16_t n = (uint16_t)(0xA000u + peek16(AT16(name, i)));
    uint8_t len = cb_peek(NAME_BANK, n);
    for (uint8_t k = 0; k < len; k++)
        hname[k] = (char)cb_peek(NAME_BANK, (uint16_t)(n + 1 + k));
    return len;
}

/* a new word, its name in hname (add_header's front put it there);
   returns its index */
BANKED_ENTRY uint16_t add_header_b(uint8_t len, uint16_t xt, uint8_t flags, uint16_t val, uint8_t ilen)
{
    if (nwords >= MAXW || nnames + len + 1 > NAMES)
        f_abort(ERR_DICTFULL);
    poke16(AT16(name, nwords), nnames);
    poke16(AT16(xt, nwords), xt);
    poke16(AT16(val, nwords), val);
    cb_poke(HDR_BANK, AT8(flags, nwords), flags);
    cb_poke(HDR_BANK, AT8(ilen, nwords), ilen);
    uint16_t n = (uint16_t)(0xA000u + nnames);
    cb_poke(NAME_BANK, n, len);
    for (uint8_t k = 0; k < len; k++)
        cb_poke(NAME_BANK, (uint16_t)(n + 1 + k), (uint8_t)hname[k]);
    nnames = (uint16_t)(nnames + len + 1);
    uint16_t h = HEAD(r_hash(len)); /* to the head of its bucket */
    hpoke(NEXT(nwords), hpeek(h));
    hpoke(h, nwords);
    return nwords++;
}

/* n bytes of data space (fcore.c's data_take stub: here, out of resident
   RAM, 2026-12-29; its callers are the C words, in their banks) */
BANKED_ENTRY uint16_t data_take_b(uint16_t n)
{
    uint16_t a = dp;
    if ((uint32_t)dp + n > DP_TOP)
        f_abort(ERR_DATAFULL);
    dp += n;
    return a;
}

/* a cell of data space (or ordinary RAM): fcore.c's d_peek16 stub (here,
   out of resident RAM) */
BANKED_ENTRY uint16_t d_peek16_b(uint16_t a) { return d_peek(a) | (uint16_t)d_peek((uint16_t)(a + 1)) << 8; }

/* REFILL: the next line of the input into tib, from the program (the test
   file, the keyboard; forth_read_line). 0 at the end of the input, and
   always for a string being EVALUATEd (src_id -1). fcore.c's refill
   stub (here, out of resident RAM). */
BANKED_ENTRY uint8_t refill_b(void)
{
    uint8_t r;
    if (src_id == 0xFFFF)
        return 0;
    if (src_id)
        return b5_file_refill(); /* a file being included */
    r = forth_read_line(); /* the program's: the next line typed (or the test's) */
    if (r)       /* none (inside Logo, at the end of FORTH's text): the  */
        tin = 0; /* line goes on after REFILL, not again from its start */
    return r;
}
