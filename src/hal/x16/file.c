/* file.c — text files through the KERNAL and CMDR-DOS (SD card, or the
   host filesystem in x16emu): the Logo library (LOGOLIB/NAME.LG), LOAD,
   SAVE, OPENREAD/OPENWRITE. When X16 Logo runs from its cartridge, a
   file to read that isn't on the SD card (or with no SD card) is looked
   for in the cartridge's copy of the library (below).

   Up to HAL_FILES files are open at once. Handle h uses logical file
   and secondary address FIRST_LFN + h (4-9) on drive 8; the test build's
   TEST.LG input and output use 2 and 3, and the drive's command channel
   is 15. In Logo with Forth, Forth's files share 4-9: each side takes a
   number the other hasn't open. Every read or write selects its channel (CHKIN/CHKOUT ... CLRCHN),
   so open files never get in each other's way.

   Lines are read up to '\n', '\r' or "\r\n"; written lines end with
   '\n', so files can be edited on a PC. hal_fgetc gives the bytes as
   they are (READCHAR: binary files).

   OPENUPDATE opens with ",S,M" (read and write; CMDR-DOS makes the file
   if it isn't there), then goes to the end. Positions use CMDR-DOS's
   command channel: "P" ch p0 p1 p2 p3 sets one, "T" ch answers
   "07,pppppppp ssssssss,00,00" (position and size in hex; ROM R48 and
   later). ch is the file's secondary address (FIRST_LFN + h).

   Low RAM: opening (all of it), reading and closing run from code bank
   BANK_FILES (15), behind small resident wrappers at the end of this file;
   hal_fputc and hal_feof stay resident, as console output (con_putc)
   can be sent to a file from any bank. The room left on the card
   (hal.h hal_room) is read by room.c; files are closed by dir.c. File names and buffers passed in
   must be in low RAM (not another bank's rodata). */
#include <cbm.h>

#include "core/bank.h"
#include "hal/hal.h"

#if defined(LOGO_SELFTEST)   /* SELFTEST.PRG has no code banks */
#define BANKED
#define BANKED_DATA
#else
#define BANKED __attribute__((section(".bank15.text"), noinline))
#define BANKED_DATA __attribute__((section(".bank15.data")))
/* string constants too: only the banked code uses them */
#pragma clang section rodata = ".bank15.rodata"
#endif

#include "drive.h"
#include "file.h"

/* in_use: 0 free, IN_DRIVE a file on the drive, IN_CART one in the
   cartridge */
/* in_use and at_eof are shared with filepos.c (file.h) */
/* Logo with Forth (make LOGO_FORTH=1): Forth's open files (forth/src/
   sys5.c f_open) use the same logical file numbers, so a handle Forth
   has open is skipped here, as Forth skips Logo's (fsys.h) */
#if defined(LOGO_FORTH)
extern uint8_t f_open[HAL_FILES];
#define LFN_TAKEN_ELSEWHERE(h) (f_open[h])
#else
#define LFN_TAKEN_ELSEWHERE(h) 0
#endif
uint8_t in_use[HAL_FILES];
bool at_eof[HAL_FILES];
/* a line ended with '\r': a '\n' straight after it belongs to it
   (cleared by a seek: filepos.c) */
bool after_cr[HAL_FILES];

/* how writing each file went (file.h); resident, for hal_fputc */
uint8_t wrote[HAL_FILES];
uint16_t hal_room = HAL_ROOM_ANY;   /* room.c reads it */
bool hal_full;
static uint8_t room_tick;   /* bytes into the page being written */

/* ---- the cartridge's library -----------------------------------------
   The cartridge build (tools/make_cart.py, cart/boot.s) keeps the
   library in cartridge ROM: bank 32 starts "CX16" ... "LOGO", and its
   header gives the place of a directory of entries
     name, NUL-ended ("LOGOLIB/MAP.LG")   address (2)   bank   size (2)
   ending with an empty name. The bytes run on from $FFFF to $C000 in
   the next bank. Only reading: a file on the drive comes first, so a
   changed copy on the SD card wins. */
#define CART_HDR_LIB 0xC016   /* the directory's place (a cart_pos) */

/* a place in cartridge ROM; cart_get (cartrom.s) gives the byte there
   and moves on */
struct cart_pos {
    uint16_t addr;   /* $C000-$FFFF */
    uint8_t bank;    /* 32-255 */
};
uint8_t cart_get(struct cart_pos *p);

/* an open cartridge file: where it's up to, and how many bytes are left
   (the same layout as a directory entry after the name) */
static struct cart_file {
    struct cart_pos at;
    uint16_t left;
} cart[HAL_FILES] BANKED_DATA;

static BANKED uint8_t upper(uint8_t c) { return c >= 'a' && c <= 'z' ? (uint8_t)(c - 32) : c; }

/* read n bytes from p into to */
static BANKED void cart_read(struct cart_pos *p, void *to, uint8_t n)
{
    for (uint8_t *d = to; n; --n)
        *d++ = cart_get(p);
}

/* open file `name` from the cartridge as handle h; false if there's no
   X16 Logo cartridge, or no such file in it */
static BANKED bool cart_open(const char *name, int8_t h)
{
    /* "CX16", the jump to the boot code, "LOGO" (cart/boot.s) */
    const char *sig = "CX16...LOGO";
    struct cart_pos p = {0xC000, 32};
    for (uint8_t i = 0; sig[i]; ++i)
        if (cart_get(&p) != (uint8_t)sig[i] && sig[i] != '.')
            return false;
    p.addr = CART_HDR_LIB;
    struct cart_pos dir;
    cart_read(&p, &dir, sizeof dir);
    p = dir;
    for (;;) {
        uint8_t i = 0;
        bool same = true;
        uint8_t c;
        while ((c = cart_get(&p)) != 0) {
            if (upper(c) != upper((uint8_t)name[i]))
                same = false;
            if (same)
                ++i;
        }
        if (!same || name[i]) {
            if (i == 0 && same)
                return false;   /* the empty name: the end */
            p.addr += sizeof(struct cart_file);   /* stays in the bank: */
            if (p.addr < 0xC000) {                /* or past $FFFF */
                p.addr += 0xC000;
                ++p.bank;
            }
            continue;
        }
        cart_read(&p, &cart[h], sizeof(struct cart_file));
        return true;
    }
}

/* the next byte of file h: -1 if there's none (an error, or the end);
   at_eof[h] set once the last one has been read. For a file on the
   drive, its channel must be the input (CHKIN). */
static BANKED int next_byte(int8_t h)
{
    if (in_use[h] == IN_CART) {
        struct cart_file *f = &cart[h];
        if (!f->left) {
            at_eof[h] = true;
            return -1;
        }
        if (!--f->left)
            at_eof[h] = true;
        return cart_get(&f->at);
    }
    uint8_t c = cbm_k_chrin();
    uint8_t st = cbm_k_readst();
    if (st & ~0x40) {   /* error: no byte */
        at_eof[h] = true;
        return -1;
    }
    if (st & 0x40)      /* that was the last byte */
        at_eof[h] = true;
    return c;
}

/* select / unselect file h's channel, for a file on the drive */
static BANKED void chan_in(int8_t h)
{
    if (in_use[h] == IN_DRIVE)
        cbm_k_chkin((uint8_t)(FIRST_LFN + h));
}

static BANKED void chan_done(int8_t h)
{
    if (in_use[h] == IN_DRIVE)
        cbm_k_clrch();
}

static BANKED int8_t fopen_b(const char *name, char mode)
{
    int8_t h = 0;
    while (h < HAL_FILES && (in_use[h] || LFN_TAKEN_ELSEWHERE(h)))
        ++h;
    if (h == HAL_FILES)
        return -1;   /* all in use */
    /* writing: "@:" replaces an existing file, ",S,W" opens it to
       write; appending: ",S,A"; update: ",S,M"; built in file.h
       DOS_NAME (up to 2 + 248 + 4 characters) */
    const char *dname = name;
    if (mode != 'r') {
        char *p = DOS_NAME;
        if (mode == 'w') {
            *p++ = '@';
            *p++ = ':';
        }
        for (const char *s = name; *s && p < DOS_NAME + 2 + HAL_NAME_MAX; ++s)
            *p++ = *s;
        *p++ = ',';
        *p++ = 'S';
        *p++ = ',';
        *p++ = mode == 'w' ? 'W' : mode == 'a' ? 'A' : 'M';
        *p = 0;
        dname = DOS_NAME;
    }
    uint8_t lfn = (uint8_t)(FIRST_LFN + h);
    cbm_k_setnam(dname);
    cbm_k_setlfs(lfn, DRIVE, lfn);
    uint8_t where = IN_DRIVE;
    if (cbm_k_open())
        where = 0;
    else if (drive_status() >= 20) {   /* 00-19 are OK messages */
        cbm_k_close(lfn);
        where = 0;
    }
    if (!where && mode == 'r' && cart_open(name, h))
        where = IN_CART;
    if (!where)
        return -1;
    in_use[h] = where;
    at_eof[h] = false;
    after_cr[h] = false;
    return h;   /* update mode: hal_fopen goes to the end (filepos.c) */
}

static BANKED int freadline_b(int8_t h, char *buf, uint16_t max)
{
    if (at_eof[h])
        return -1;
    uint16_t n = 0;
    uint16_t cut = 0;
    bool got_line = false;
    chan_in(h);
    bool cr = after_cr[h];
    while (!got_line && !at_eof[h]) {
        int c = next_byte(h);
        if (c < 0)
            break;
        if (c == '\n' && cr) {   /* the rest of a "\r\n" */
            cr = false;
            continue;
        }
        cr = c == '\r';
        if (c == '\n' || cr)
            got_line = true;
        else if (n + 1 < max)
            buf[n++] = (char)c;
        else
            cut = HAL_LONG;   /* said, not cut silently */
    }
    after_cr[h] = cr;
    chan_done(h);
    buf[n] = 0;
    if (at_eof[h] && n == 0 && !got_line)
        return -1;
    return (int)(n | cut);
}

static BANKED int fgetc_b(int8_t h)
{
    if (at_eof[h])
        return -1;
    chan_in(h);
    int c = next_byte(h);
    chan_done(h);
    after_cr[h] = false;
    return c;
}

bool hal_feof(int8_t h) { return at_eof[h]; }

/* CHKOUT makes the drive listen on the file's channel; CIOUT then sends
   the byte, as CHROUT would, but without passing through CHROUT itself,
   which x16emu -echo copies to the test log (the file's contents would
   show up as console output in the emulator tests). A file read to its
   end has been closed by the drive (filepos.c): asking its position
   opens it again, at its end, so writing adds to it. */
bool hal_fputc(int8_t h, char c)
{
    uint8_t i = (uint8_t)h;
    if (hal_room != HAL_ROOM_ANY && !++room_tick) {   /* never fill the card */
        if (!hal_room && !hal_room_for(256)) {
            wrote[i] |= HAL_CUT;
            --room_tick;   /* the next byte asks again */
            return false;
        }
        --hal_room;
    }
    if (at_eof[i]) {
        uint32_t end;
        hal_ftell(h, &end);
    }
    cbm_k_chkout((uint8_t)(FIRST_LFN + i));
    cbm_k_ciout((uint8_t)c);
    uint8_t st = cbm_k_readst();
    cbm_k_clrch();
    wrote[i] |= st ? WROTE | HAL_WERR : WROTE;
    return st == 0;
}

/* ---- resident entry points (bank.h rule 2) --------------------------- */

/* opening, all of it in this bank (2026-12-29: it was resident; room in
   low RAM for Forth inside Logo): the card's room for a file to write,
   (hal_room_for's stub), fopen_b, then filepos.c's note of it (file_opened's stub) */
BANKED int8_t fopen_all_b(const char *name, char mode)
{
    hal_full = mode != 'r' && !hal_room_for(1);
    if (hal_full)
        return -1;
    int8_t h = fopen_b(name, mode);
    if (h >= 0)
        file_opened(h, mode);   /* filepos.c */
    return h;
}
FAR_STUB(int8_t, hal_fopen, (const char *name, char mode), (name, mode), BANK_FILES, fopen_all_b)

FAR_STUB(int, hal_fgetc, (int8_t h), (h), BANK_FILES, fgetc_b)

/* a C wrapper, not a FAR_STUB: link-time optimisation passes its
   constant inputs on into the target, which a stub would stop */
__attribute__((noinline)) int hal_freadline(int8_t h, char *buf, uint16_t max)
{
    return FAR(BANK_FILES, freadline_b(h, buf, max));
}


