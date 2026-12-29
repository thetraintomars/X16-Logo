/* dos17.c — X16 Forth's file-system words over x16-kit/dos, in bank 17
   (FILES_BANK, with the kit's dos.c: dos_config.h); f_x16's numbers from
   X_DIR (fsys.h), which sys_dispatch6 passes here (main.c's
   b17_dos_word). Tim, 2026-12-29: Logo's DIR, FILES, DIRS, a
   CD, and DOS commands for the rest (MD and RD by DOS" for now).

     DIR ( -- )             the folders (each with a /), then the files,
                            each sorted, one a line (Logo's DIR)
     FILES ( -- ), DIRS ( -- )  the files, the folders
     DIR" pattern" ( -- )   those matching pattern (* ends it, ? any one
                            character), which may start with a folder:
                            DIR" LIB/B?.FS" (in a definition too); the
                            word under it: (DIR) ( addr u -- )
     CD name ( -- )         into folder name (.. up, // the top): "No
                            such file" if there is none; (CD) ( addr u -- )
     DOS" command" ( -- )   a command to the drive (CMDR-DOS: S:name
                            erases, R:new=old renames, C:new=old copies,
                            MD:name and RD:name make and remove a folder
                            ...); in a definition too; the word under it:
                            DOS ( addr u -- )
     DOS-STATUS ( -- n )    the drive's answer to the last DOS command (0
                            OK, 1 files erased, 20 and up an error: 62 no
                            such file, 30-34 a bad command), or, with no
                            command since, its status now
     DOS-MESSAGE ( -- addr u )  that answer in full: "62,FILE NOT FOUND,00,00"

   The listings are sorted (heapsort) with their names packed in RAM
   banks from the allocator (fbank.c), given back after: up to MAX_NAMES
   (4096) of them, each cut to NAME_LEN characters, a last line saying
   how many more there were. */
#pragma clang section text = ".bank17.text" rodata = ".bank17.rodata"

#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "dos.h"
#include "forth.h"
#include "fsys.h"

#define NAME_LEN 40
/* a listing's names, packed as they come (a byte, 1 for a folder, then
   the name and its NUL; none across a bank's end) in up to NAME_BANKS
   banks from the allocator, and an index of them in one more: a word a
   name, bank k (0-3) * 8192 + the offset there, so up to MAX_NAMES
   names. All given back after; a listing an error or Stop cut short
   leaves them, so the next gives those back first. */
#define NAME_BANKS 4
#define MAX_NAMES 4096
static uint8_t nbank[NAME_BANKS], ibank; /* (0: none) */
static uint8_t at_k;   /* packing: bank nbank[at_k], */
static uint16_t at_o;  /*   offset at_o */

/* the drive's last answer: its code (resident), and its text at the top
   of data space (forth.h DOSMSG_ADDR: DOS-MESSAGE gives Forth its
   address), NUL-ended */
static uint8_t dos_code, dos_kept;

/* the answer's text into data space */
static void keep_msg(const char *m)
{
    uint8_t k = 0;
    do
        d_poke((uint16_t)(DOSMSG_ADDR + k), (uint8_t)m[k]);
    while (m[k++] && k < DOSMSG_MAX);
    d_poke((uint16_t)(DOSMSG_ADDR + DOSMSG_MAX - 1), 0);
}

/* a Forth string into a C one (NUL-ended, at most n - 1 characters) */
static void take(uint16_t a, uint16_t u, char *s, uint8_t n)
{
    uint8_t k;
    for (k = 0; k < u && k + 1 < n; k++)
        s[k] = (char)d_peek((uint16_t)(a + k));
    s[k] = 0;
}

static void give_back(void)
{
    for (uint8_t k = 0; k < NAME_BANKS; k++)
        if (nbank[k]) {
            bank_free(nbank[k], 1);
            nbank[k] = 0;
        }
    if (ibank)
        bank_free(ibank, 1);
    ibank = 0;
}

/* name e's byte k (0: its folder byte) */
static uint8_t nbyte(uint16_t e, uint8_t k)
{
    return cb_peek(nbank[e >> 13], (uint16_t)((0xA000u | (e & 0x1FFF)) + k));
}

/* the index's entry i */
static uint16_t idx(uint16_t i)
{
    uint16_t a = (uint16_t)(0xA000u + 2 * i);
    return (uint16_t)(cb_peek(ibank, a) | cb_peek(ibank, (uint16_t)(a + 1)) << 8);
}

static void set_idx(uint16_t i, uint16_t v)
{
    uint16_t a = (uint16_t)(0xA000u + 2 * i);
    cb_poke(ibank, a, (uint8_t)v);
    cb_poke(ibank, (uint16_t)(a + 1), (uint8_t)(v >> 8));
}

/* name a sorts before name b: folders first, then as strcmp would */
static bool before(uint16_t a, uint16_t b)
{
    uint8_t x = nbyte(a, 0), y = nbyte(b, 0);
    if (x != y)
        return x > y;
    for (uint8_t k = 1;; k++) {
        x = nbyte(a, k);
        y = nbyte(b, k);
        if (x != y)
            return x < y;
        if (!x)
            return false;
    }
}

/* heapsort's sift: entry i down into its place in the heap of n */
static void sift(uint16_t i, uint16_t n)
{
    uint16_t v = idx(i);
    for (;;) {
        uint16_t c = (uint16_t)(2 * i + 1);
        if (c >= n)
            break;
        uint16_t cv = idx(c);
        if (c + 1 < n) {
            uint16_t r = idx((uint16_t)(c + 1));
            if (before(cv, r)) {
                c++;
                cv = r;
            }
        }
        if (!before(v, cv))
            break;
        set_idx(i, cv);
        i = c;
    }
    set_idx(i, v);
}

/* the name packed: its entry, or 0xFFFF if there's no room (the banks
   are full, or the allocator has none) */
static uint16_t pack(const char *name, bool d)
{
    uint8_t len = 0;
    while (name[len])
        len++;
    if (at_o + len + 2 > 0x2000u) { /* on into another bank */
        if (at_k + 1 >= NAME_BANKS || !(nbank[at_k + 1] = bank_alloc(1)))
            return 0xFFFF;
        at_k++;
        at_o = 0;
    }
    uint16_t e = (uint16_t)((uint16_t)at_k << 13 | at_o), w = (uint16_t)(0xA000u | at_o);
    cb_poke(nbank[at_k], w, d);
    for (uint8_t k = 0; k <= len; k++)
        cb_poke(nbank[at_k], (uint16_t)(w + 1 + k), (uint8_t)name[k]);
    at_o = (uint16_t)(at_o + len + 2);
    return e;
}

/* a listing (want: 1 files, 2 folders, 3 both: folders first), sorted,
   one a line; past MAX_NAMES (or the banks' room) a last line says how
   many more there were */
static void list(const char *path, const char *pattern, uint8_t want)
{
    char name[NAME_LEN + 1];
    bool d;
    uint16_t n = 0, more = 0;
    give_back();
    if (!(ibank = bank_alloc(1)) || !(nbank[0] = bank_alloc(1))) {
        give_back();
        f_abort(ERR_DATAFULL);
    }
    at_k = 0;
    at_o = 0;
    if (!dos_dir_open(path, pattern, want == 2)) {
        give_back();
        f_abort(ERR_NOFILE);
    }
    while (dos_dir_next(name, sizeof name, &d))
        if (want == 3 || d == (want == 2)) {
            uint16_t e = n < MAX_NAMES ? pack(name, d) : 0xFFFF;
            if (e == 0xFFFF)
                more++;
            else
                set_idx(n++, e);
        }
    dos_dir_close();
    /* heapsort: folders first, then by name */
    for (uint16_t i = n / 2; i-- > 0;)
        sift(i, n);
    for (uint16_t m = n; m-- > 1;) {
        uint16_t t = idx(0);
        set_idx(0, idx(m));
        set_idx(m, t);
        sift(0, m);
    }
    for (uint16_t i = 0; i < n; i++) {
        uint16_t e = idx(i);
        uint8_t c;
        for (uint8_t k = 1; (c = nbyte(e, k)) != 0; k++)
            f_putc(c);
        if (nbyte(e, 0))
            f_putc('/');
        f_putc(0x0D);
    }
    if (more) { /* "(and 12 more)" */
        char t[6];
        uint8_t k = 0;
        do
            t[k++] = (char)('0' + more % 10);
        while ((more /= 10) != 0);
        for (const char *p = "(and "; *p; p++)
            f_putc((uint8_t)*p);
        while (k)
            f_putc((uint8_t)t[--k]);
        for (const char *p = " more)\r"; *p; p++)
            f_putc((uint8_t)*p);
    }
    give_back();
}

BANKED_ENTRY void dos_word(uint8_t id)
{
    char s[DOS_CMD_MAX + 1];
    if (id >= X_FARALLOT) {
        far_word(id); /* far memory's words (far17.c, in this bank) */
        return;
    }
    switch (id) {
    case X_DIR:
        list("", "", 3);
        break;
    case X_FILES:
    case X_DIRS:
        list("", "", id == X_FILES ? 1 : 2);
        break;
    case X_PDIR: { /* ( addr u -- ): a pattern, after its last / a folder's */
        uint16_t u = pop(), a = pop();
        take(a, u, s, sizeof s);
        char *slash = 0;
        for (char *p = s; *p; ++p)
            if (*p == '/')
                slash = p;
        if (slash) {
            *slash = 0;
            list(s, slash + 1, 3);
        } else {
            list("", s, 3);
        }
        break;
    }
    case X_PCD:
    case X_DOS: { /* ( addr u -- ) */
        uint16_t u = pop(), a = pop();
        uint8_t k = 0;
        if (id == X_PCD) {
            s[k++] = 'C';
            s[k++] = 'D';
            s[k++] = ':';
        }
        take(a, u, s + k, (uint8_t)(sizeof s - k));
        char m[DOSMSG_MAX];
        dos_code = dos_command_msg(s, m, sizeof m);
        keep_msg(m);
        dos_kept = 1;
        if (id == X_PCD && dos_code >= 20)
            f_abort(ERR_NOFILE);
        break;
    }
    case X_DOSSTATUS:
        if (!dos_kept) {
            char m[DOSMSG_MAX];
            dos_code = dos_status(m, sizeof m);
            keep_msg(m);
        }
        dos_kept = 0;
        push(dos_code);
        break;
    case X_DOSMESSAGE: {
        uint8_t n = 0;
        while (n < DOSMSG_MAX && d_peek((uint16_t)(DOSMSG_ADDR + n)))
            n++;
        push(DOSMSG_ADDR);
        push(n);
        break;
    }
    }
}
