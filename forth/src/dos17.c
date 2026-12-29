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

   The listings are sorted with their names in RAM bank NAMES_BANK, up
   to MAX_NAMES of them, each cut to NAME_LEN characters. */
#pragma clang section text = ".bank17.text" rodata = ".bank17.rodata"

#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "dos.h"
#include "forth.h"
#include "fsys.h"

#define NAMES_BANK DIR_NAMES_BANK /* forth.h */
#define NAME_LEN 40
#define MAX_NAMES 200
#define SLOT(i) ((uint16_t)(0xA000u + (uint16_t)(i) * (NAME_LEN + 2)))

/* resident: the answer kept (DOS-MESSAGE gives Forth its address) */
static char dos_msg[48];
static uint8_t dos_code, dos_kept;
static uint8_t order[MAX_NAMES] __attribute__((section(".bank17.data.dos17")));

/* a Forth string into a C one (NUL-ended, at most n - 1 characters) */
static void take(uint16_t a, uint16_t u, char *s, uint8_t n)
{
    uint8_t k;
    for (k = 0; k < u && k + 1 < n; k++)
        s[k] = (char)d_peek((uint16_t)(a + k));
    s[k] = 0;
}

/* names a and b (slots), compared as strcmp would */
static int8_t cmp(uint8_t a, uint8_t b)
{
    for (uint8_t k = 0;; k++) {
        uint8_t x = cb_peek(NAMES_BANK, (uint16_t)(SLOT(a) + 1 + k)), y = cb_peek(NAMES_BANK, (uint16_t)(SLOT(b) + 1 + k));
        if (x != y)
            return x < y ? -1 : 1;
        if (!x)
            return 0;
    }
}

/* a listing (want: 1 files, 2 folders, 3 both: folders first), sorted,
   one a line */
static void list(const char *path, const char *pattern, uint8_t want)
{
    char name[NAME_LEN + 1];
    bool d;
    uint8_t n = 0;
    if (!dos_dir_open(path, pattern, want == 2))
        f_abort(ERR_NOFILE);
    while (dos_dir_next(name, sizeof name, &d))
        if (n < MAX_NAMES && (want == 3 || d == (want == 2))) {
            uint16_t s = SLOT(n);
            cb_poke(NAMES_BANK, s, d); /* a folder? then the name */
            uint8_t k = 0;
            do
                cb_poke(NAMES_BANK, (uint16_t)(s + 1 + k), (uint8_t)name[k]);
            while (name[k++]);
            order[n] = n;
            n++;
        }
    dos_dir_close();
    /* insertion sort: folders first, then by name */
    for (uint8_t i = 1; i < n; i++)
        for (uint8_t j = i; j > 0; j--) {
            uint8_t a = order[j - 1], b = order[j];
            uint8_t da = cb_peek(NAMES_BANK, SLOT(a)), db = cb_peek(NAMES_BANK, SLOT(b));
            if (da > db || (da == db && cmp(a, b) <= 0))
                break;
            order[j - 1] = b;
            order[j] = a;
        }
    for (uint8_t i = 0; i < n; i++) {
        uint16_t s = SLOT(order[i]);
        uint8_t c;
        for (uint8_t k = 0; (c = cb_peek(NAMES_BANK, (uint16_t)(s + 1 + k))) != 0; k++)
            f_putc(c);
        if (cb_peek(NAMES_BANK, s))
            f_putc('/');
        f_putc(0x0D);
    }
}

BANKED_ENTRY void dos_word(uint8_t id)
{
    char s[DOS_CMD_MAX + 1];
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
        dos_code = dos_command_msg(s, dos_msg, sizeof dos_msg);
        dos_kept = 1;
        if (id == X_PCD && dos_code >= 20)
            f_abort(ERR_NOFILE);
        break;
    }
    case X_DOSSTATUS:
        if (!dos_kept)
            dos_code = dos_status(dos_msg, sizeof dos_msg);
        dos_kept = 0;
        push(dos_code);
        break;
    case X_DOSMESSAGE: {
        uint8_t n = 0;
        while (dos_msg[n])
            n++;
        push((uint16_t)(uintptr_t)dos_msg);
        push(n);
        break;
    }
    }
}
