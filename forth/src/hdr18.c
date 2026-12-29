/* hdr18.c — the word headers' routines that need not be resident, in
   bank 18 (SYS18_BANK, with EDIT's words; 2026-12-29, room in low RAM
   for Forth inside Logo). main.c's stubs reach them: hdr_get,
   hdr_flags, hdr_name, and add_header's writing after its resident
   front has copied the name into hname. They read and write the header
   banks a byte at a time through the resident cb_peek and cb_poke (each
   maps the bank and puts this one back); find's scan, which must be
   fast, is resident.s's r_find.

   The table: the fields in HDR_BANK, as struct htab (parallel arrays,
   so r_find reaches a word's flags and name offset by its index), the
   names in NAME_BANK (each its length, then its characters, as given). */
#pragma clang section text = ".bank18.text" rodata = ".bank18.rodata"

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
    return nwords++;
}
