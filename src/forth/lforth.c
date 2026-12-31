/* lforth.c — X16 Logo's side of Forth's core (phase 4, 2026-12-29/30;
   built only with make LOGO_FORTH=1): the program's part that
   forth/src/fsys.h lists, and the resident ends of FORTH, FORTHDEFINE,
   FORTHCALL and FORTHLOAD, Logo's ways in (their work is lforth31.c's,
   in bank 31; the table's entries are in bank 7).

   For now: output through Logo's console; input lines only from
   FORTHLOAD's file (REFILL at the end of FORTH's text ends it); no FAST
   (FAST_SIZE 2) and no far memory; of the X16 words SETPIXEL and PIXEL
   (lforth.s, kernel.s's fast path, lforth31.c's slow one); no
   preludes; nothing to do while a word waits. Forth starts at the
   first call. */
#define FORTH_IN_LOGO 1
#include <stdbool.h>
#include <stdint.h>

#include "core/bank.h" /* (before forth.h: it includes x16-kit/banks after its BANK_GET) */
#include "console.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/obj.h"
#include "core/parse.h"
#include "core/printer.h"
#include "core/stack.h"
#include "core/word.h"
#include "forth.h"
/* hal.h's fm_chosen is a macro (Logo's FM state at $04F0); fsys.h
   declares Forth's variable of that name, which this file doesn't use */
#undef fm_chosen
#include "fsys.h"
#include "lforth.h"
#include "prims/prims.h"

uint8_t fast_mem[FAST_SIZE];

/* Logo's open files and Forth's share logical files 4-9, each skipping
   the other's (src/hal/x16/file.c, fsys.h LFN_TAKEN_ELSEWHERE): their
   tables must match */
_Static_assert(HAL_FILES == NFILES, "Logo's and Forth's file tables differ");

/* Forth's bank allocator (fbank.c in FORTH.PRG): none yet inside Logo,
   so only what far17.c and MARKER read, set so far memory has nothing
   (FAR-BUFFER: -8, FAR-UNUSED 0); the shared allocator comes later */
uint8_t bank_top, bank_used[1], far_hb = FIXED_BANKS, far_end = FIXED_BANKS;
uint16_t far_ho;
void bank_init(void) {}
volatile uint8_t forth_trail_any;
void forth_trails(void) {}

/* every character Forth prints: a CR a new line, other control codes
   dropped (as FORTH.PRG's fcon.c). While lf_to_err is set (lf_failed,
   below) Forth's error message goes into Logo's instead, without its
   CR, so a Forth error is an ordinary Logo error. */
bool lf_to_err;
void f_putc(uint8_t c)
{
    if (c == 0x0D) {
        if (!lf_to_err)
            con_putc('\n');
    } else if ((c >= 0x20 && c < 0x7F) || c >= 0xA0) {
        if (lf_to_err)
            err_putc((char)c);
        else
            con_putc((char)c);
    }
}

/* REFILL at the prompt's level: the next line of FORTHLOAD's file, if
   one is being read (lforth31.c lf_read_b), else the end (FORTH's text
   is one line) */
int8_t lf_file = -1;
FAR_STUB(uint8_t, lf_read, (void), (), SYS18_BANK, lf_read_b)
uint8_t forth_read_line(void) { return lf_file < 0 ? 0 : lf_read(); }

/* an X16 word from the interpreter, and from compiled code the slow
   way (lforth.s lfx_slow): lforth28.c lf_x16_b */
FARV_STUB(forth_x16_word, (uint8_t id), (id), SYS3_BANK, lf_x16_b)

/* file names (fsys.h): Forth's paths and SETPREFIX's folder, in Logo's
   heap (lforth30.c); the DOS string is built in Logo's DOS_NAME
   (hal/x16/file.h, fsys.h f_namebuf) */
FAR_STUB(uint8_t, lf_names, (uint8_t op, uint8_t h, char *p, uint8_t n), (op, h, p, n), SYS5_BANK, lf_names_b)

/* the X16 words' table (fsys.h): their names, each NUL-ended, and
   numbers, FORTH.PRG's (fsys.h's X_ list), so sys2.c makes them and
   compiled code calls f_x16 with them. For now SETPIXEL and PIXEL. */
#define LF_TABLE __attribute__((section(".fsys1.rodata.lforth")))
const char x16_names[] LF_TABLE = "setpixel\0pixel\0"
    "item@\0item!\0items\0" "2item@\0" "2item!\0" "3item@\0" "3item!\0"
    "items>cells\0cells>items";
const uint8_t x16_ids[] LF_TABLE = {X_SETPIXEL, X_PIXEL, X_ITEMF, X_ITEMS_, X_ITEMSN,
                                    X_2ITEMF, X_2ITEMS, X_3ITEMF, X_3ITEMS,
                                    X_TOCELLS, X_TOITEMS};
const uint8_t x16_count[2] LF_TABLE = {sizeof x16_ids, 0};
const struct forth_prelude forth_preludes[1] = {{0, 0}};
const uint8_t forth_npreludes = 0;

/* ---- FORTH, FORTHDEFINE, FORTHCALL: lforth31.c --------------------

   The primitives' code is in Forth's bank 31 (SYS18_BANK, which has
   room), which prims.def's 4-bit bank field can't name: their table
   entries (REPL, bank 7) are these, each a call through lf_op's stub. */
FAR_STUB(obj, lf_op, (uint8_t op), (op), SYS18_BANK, lf_op_b)
#define LF_ENTRY __attribute__((section(".bank7.text.lforth")))
LF_ENTRY obj p_forth(void) { return lf_op(LF_FORTH); }
LF_ENTRY obj p_forthdefine(void) { return lf_op(LF_DEFINE); }
LF_ENTRY obj p_forthcall(void) { return lf_op(LF_CALL); }
LF_ENTRY obj p_forthxt(void) { return lf_op(LF_XT); }
LF_ENTRY obj p_forthload(void) { return lf_op(LF_LOAD); }
/* FORTHARRAY and FORTHFREE (trial): through stubs kept in bank 7
   itself, beside their entries, so they cost no resident RAM
   (far_tramp reads a stub's bytes before it maps the other bank); not
   more of lf_op's cases, which would lengthen its switch's resident
   jump table */
#pragma clang section text = ".bank7.text.lforth"
FAR_STUB(obj, lf_array_s, (void), (), SYS18_BANK, lf_array_b)
FAR_STUB(obj, lf_free_s, (void), (), SYS18_BANK, lf_free_b)
#pragma clang section text = ""
LF_ENTRY obj p_fortharray(void) { return lf_array_s(); }
LF_ENTRY obj p_forthfree(void) { return lf_free_s(); }
FAR_STUB(obj, lf_fast, (obj p, obj args), (p, args), SYS18_BANK, lf_fast_b)

/* print_obj's output for FORTH's text: resident, as print_obj calls it
   from its own bank; lf_n past TIBMAX if the text didn't fit */
uint8_t lf_n;
void lf_put(char c)
{
    if (lf_n < TIBMAX)
        tib[lf_n++] = c;
    else
        lf_n = TIBMAX + 1;   /* too long: FORTH says so */
}
