/* edit18.c — X16 Forth's EDIT, over x16-kit/edit (the editor and its
   screen in bank 14, edit_config.h, through main.c's b14_* stubs), in
   bank 18 (SYS18_BANK, its own: bank 8, where it was, had filled to the
   byte, and no other had room in both builds; 2026-12-29): f_x16's
   numbers from X_EDITOPEN (fsys.h), which sys_dispatch8 passes here
   (main.c's b18_edit_word). Tim's plan (2026-12-29):
   EDIT edits files; F1 F7 F8 F9 run the DEFER words EDIT-F1 ... EDIT-F9.

     EDIT name ( -- )   the file name into the editor (a new file if
                        there is none); F2 saves it back and leaves, F10
                        (or Esc, STOP) leaves without saving; F1 F7 F8 F9
                        run EDIT-F1 EDIT-F7 EDIT-F8 EDIT-F9 with the
                        editor's screen put away, then the editor comes
                        back, the cursor where it was, unless the word
                        ran EDIT-DONE. Their actions to start with: F1
                        the keys, F7 "no use yet", F8 saves, leaves and
                        INCLUDEs the file, F9 asks for a name and saves
                        under it (and edits that from then on). IS
                        changes them, as Logo's EDIT.Fn procedures can be
                        replaced.
     For those words: EDIT-SAVE ( -- ) (the text to the file),
     EDIT-DONE ( -- ) (leave after this key), EDIT-FILE ( -- addr u ),
     EDIT-RENAME ( addr u -- ), EDIT-MESSAGE ( addr u -- ) (on the
     status line when the editor comes back), EDIT-LINE ( -- n ) (the
     cursor's line, from 1).

   EDIT itself is Forth (edit_prelude below, compiled at start-up, as
   bank 2's prelude), over (EDIT-OPEN) ( addr u -- ), (EDIT-RUN) ( -- k )
   (the editor's result: 0 quit, 255 saved, or the function key) and
   (EDIT-DONE?) ( -- flag ), with F1's and F7's first actions in C
   ((EDIT-HELP), (EDIT-NOUSE), and F9's question (EDIT-ASK): their text stays here, not in data
   space). The text lives in 5 banks from the allocator (fbank.c, at the
   first EDIT); file 3 reads and writes it. */
#pragma clang section text = ".bank18.text" rodata = ".bank18.rodata"

#include <cbm.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "edit.h"
#include "forth.h"
#include "fsys.h"

#define ED_LFN 3
#define CMD_LFN 15
#define DRIVE 8
#define NAME_MAX 40

/* resident (as all sys*.c data): EDIT-FILE's name is Forth's to read,
   the message the editor's bank's (bank 14) */
static char ed_name[NAME_MAX + 8]; /* the name, then room for "@:" ",S,W" */
static uint8_t ed_nlen;
static char ed_msg[ED_COLS + 1];
static uint8_t ed_has_msg, ed_done;
uint8_t forth_ed_eof; /* edit_config.h: the file being read has ended */

/* the prelude: EDIT and the DEFER words' first actions, compiled at
   start-up (sys2.c reads it a line at a time); in bank 9, where there
   was room */
__attribute__((section(".bank9.rodata.edit_prelude"))) const char edit_prelude[] =
    "defer edit-f1\n"
    "defer edit-f7\n"
    "defer edit-f8\n"
    "defer edit-f9\n"
    ": (edit-load) edit-save edit-done edit-file included ;\n"
    ": (edit-saveas) (edit-ask) pad 40 accept ?dup if pad swap edit-rename edit-save then ;\n"
    "' (edit-help) is edit-f1\n"
    "' (edit-nouse) is edit-f7\n"
    "' (edit-load) is edit-f8\n"
    "' (edit-saveas) is edit-f9\n"
    ": (edit-key) dup 1 = if drop edit-f1 exit then dup 7 = if drop edit-f7 exit then"
    " 8 = if edit-f8 exit then edit-f9 ;\n"
    ": edit parse-name (edit-open) begin (edit-run) dup 1 10 within"
    " if (edit-key) (edit-done?) else drop true then until ;\n"
    /* the file system's parsing words (dos17.c has the rest) */
    ": dir\" [char] \" parse state @ if postpone sliteral postpone (dir) else (dir) then ; immediate\n"
    ": dos\" [char] \" parse state @ if postpone sliteral postpone dos else dos then ; immediate\n"
    ": cd parse-name (cd) ;\n";

/* the drive's status code (00 OK, 62 file not found; 99 no drive) */
static uint8_t dos_status(void)
{
    uint8_t code;
    cbm_k_setnam("");
    cbm_k_setlfs(CMD_LFN, DRIVE, 15);
    if (cbm_k_open())
        return 99;
    cbm_k_chkin(CMD_LFN);
    code = (uint8_t)((cbm_k_chrin() - '0') * 10);
    code = (uint8_t)(code + (cbm_k_chrin() - '0'));
    while (!(cbm_k_readst() & 0x40) && cbm_k_chrin() != 0x0D)
        ;
    cbm_k_clrch();
    cbm_k_close(CMD_LFN);
    return code;
}

/* file 3 open as the name, with pre before it and suf after; its status */
static uint8_t open_as(const char *pre, const char *suf)
{
    char nm[NAME_MAX + 8];
    uint8_t n = 0, st;
    while (*pre)
        nm[n++] = *pre++;
    for (uint8_t k = 0; k < ed_nlen; k++)
        nm[n++] = ed_name[k];
    while (*suf)
        nm[n++] = *suf++;
    nm[n] = 0;
    cbm_k_setnam(nm);
    cbm_k_setlfs(ED_LFN, DRIVE, ED_LFN);
    if (cbm_k_open()) {
        cbm_k_close(ED_LFN);
        return 99;
    }
    st = dos_status();
    if (st >= 20)
        cbm_k_close(ED_LFN);
    return st;
}

static void set_name(void)
{
    uint16_t u = pop(), a = pop();
    if (!u || u > NAME_MAX)
        f_abort(ERR_RANGE);
    for (uint8_t k = 0; k < (uint8_t)u; k++)
        ed_name[k] = (char)d_peek((uint16_t)(a + k));
    ed_nlen = (uint8_t)u;
}

static void message(const char *s, uint8_t n)
{
    for (uint8_t k = 0; k < n && k < ED_COLS; k++)
        ed_msg[k] = s[k];
    ed_msg[n < ED_COLS ? n : ED_COLS] = 0;
    ed_has_msg = 1;
}

static void save(void)
{
    if (open_as("@:", ",S,W") >= 20)
        f_abort(ERR_FILEIO);
    cbm_k_chkout(ED_LFN);
    bool ok = b14_ed_op(ED_OP_SAVE, 0, ED_LFN);
    cbm_k_clrch();
    cbm_k_close(ED_LFN);
    if (!ok || dos_status() >= 20)
        f_abort(ERR_FILEIO);
}

static const char m_new[] = " A new file";
static const char m_nouse[] = " That function key has no use yet";
static const char m_ask[] = "\rSave as: ";
/* (EDIT-HELP): F1's first action, the keys on the console */
static const char m_help[] = "\x93" "EDIT's keys\r\r"
                             "F2 save and leave       F10, Esc leave, not saving\r"
                             "F3 cut the line         F4 copy the line\r"
                             "F5 paste above          F6 find\r"
                             "F8 save, leave and INCLUDE it\r"
                             "F9 save as (a new name)\r"
                             "F1 F7 F8 F9 run EDIT-F1 ... EDIT-F9 (IS changes them)\r\r"
                             "A key: back to the text";
static const char m_full[] = " The file is too long: its end was left out";

BANKED_ENTRY void edit_word(uint8_t id)
{
    switch (id) {
    case X_EDITOPEN: { /* ( addr u -- ): the file into a new text */
        set_name();
        edbuf_open();
        ed_done = ed_has_msg = 0;
        uint8_t st = open_as("", ",S,R");
        if (st < 20) {
            cbm_k_chkin(ED_LFN);
            forth_ed_eof = 0;
            b14_ed_op(ED_OP_LOAD, 0, ED_LFN);
            cbm_k_clrch();
            cbm_k_close(ED_LFN);
            if (!b14_ed_op(ED_OP_ROOM, 0, 0))
                message(m_full, sizeof m_full - 1);
        } else if (st == 62) {
            message(m_new, sizeof m_new - 1);
        } else {
            f_abort(ERR_FILEIO);
        }
        b14_ed_op(ED_OP_START, 0, 0);
        break;
    }
    case X_EDITRUN: { /* ( -- k ) */
        int r = b14_ed_op(ED_OP_RUN, ed_has_msg ? ed_msg : 0, 0);
        ed_has_msg = 0;
        if (r == ED_SAVE)
            save();
        else if (r != ED_QUIT)
            b14_ed_screen(false); /* the console, for the key's word */
        push((uint16_t)r);
        break;
    }
    case X_EDITDONEQ:
        push(ed_done ? 0xFFFF : 0);
        break;
    case X_EDITSAVE:
        save();
        break;
    case X_EDITDONE:
        ed_done = 1;
        break;
    case X_EDITFILE:
        push((uint16_t)(uintptr_t)ed_name);
        push(ed_nlen);
        break;
    case X_EDITRENAME:
        set_name();
        break;
    case X_EDITMESSAGE: {
        uint16_t u = pop(), a = pop();
        char s[ED_COLS];
        uint8_t n = u < ED_COLS ? (uint8_t)u : ED_COLS;
        for (uint8_t k = 0; k < n; k++)
            s[k] = (char)d_peek((uint16_t)(a + k));
        message(s, n);
        break;
    }
    case X_EDITHELP:
        for (const char *s = m_help; *s; s++)
            f_putc((uint8_t)*s);
        while (!cbm_k_getin())
            ;
        break;
    case X_EDITASK: /* (EDIT-ASK): F9's question */
        for (const char *s = m_ask; *s; s++)
            f_putc((uint8_t)*s);
        break;
    case X_EDITNOUSE:
        message(m_nouse, sizeof m_nouse - 1);
        break;
    case X_EDITLINE:
        push((uint16_t)b14_ed_op(ED_OP_CURLINE, 0, 0));
        break;
    }
}
