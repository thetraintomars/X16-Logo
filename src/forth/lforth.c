/* lforth.c — X16 Logo's side of Forth's core (phase 4, step 3c,
   2026-12-29; built only with make LOGO_FORTH=1): the program's part
   that forth/src/fsys.h lists, and FORTH, Logo's way in. Resident.

   For now: output through Logo's console, no input lines (REFILL ends
   at once), 1 KB of FAST, no X16 words (f_x16, lforth.s), no
   preludes, nothing to do while a word waits. FORTH "text or FORTH
   [list] interprets the text (a list as PRINT shows it, without its
   brackets); Forth starts the first time. */
#define FORTH_IN_LOGO 1
#include <stdbool.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "console.h"
#include "core/obj.h"
#include "core/printer.h"
#include "forth.h"
#include "fsys.h"
#include "prims/prims.h"

uint8_t fast_mem[FAST_SIZE];

/* Forth's bank allocator (fbank.c in FORTH.PRG): none yet inside Logo,
   so only what far17.c and MARKER read, set so far memory has nothing
   (FAR-BUFFER: -8, FAR-UNUSED 0); the shared allocator comes later */
uint8_t bank_top, bank_used[1], far_hb = FIXED_BANKS, far_end = FIXED_BANKS;
uint16_t far_ho;
void bank_init(void) {}
volatile uint8_t forth_trail_any;
void forth_trails(void) {}

/* every character Forth prints: a CR a new line, other control codes
   dropped (as FORTH.PRG's fcon.c) */
void f_putc(uint8_t c)
{
    if (c == 0x0D)
        con_putc('\n');
    else if ((c >= 0x20 && c < 0x7F) || c >= 0xA0)
        con_putc((char)c);
}

uint8_t forth_read_line(void) { return 0; }

void forth_x16_word(uint8_t id)
{
    (void)id;
    f_abort(ERR_UNDEF);
}

/* the X16 words' table: none yet */
#define LF_TABLE __attribute__((section(".fsys1.rodata.lforth")))
const char x16_names[1] LF_TABLE = {0};
const uint8_t x16_ids[1] LF_TABLE = {0};
const uint8_t x16_count[2] LF_TABLE = {0, 0};
const struct forth_prelude forth_preludes[1] = {{0, 0}};
const uint8_t forth_npreludes = 0;

/* ---- FORTH "text, FORTH [list] ------------------------------------ */
static bool started;
static uint8_t lf_n;
static void lf_put(char c)
{
    if (lf_n < TIBMAX)
        tib[lf_n++] = c;
}

/* (in code bank 7, BANK_REPL, as prims.def's REPL entry says: out of
   resident RAM; lf_put stays resident, as print_obj calls it from
   another bank) */
__attribute__((section(".bank7.text.lforth"))) obj p_forth(void)
{
    if (!started) {
        bank_init(); /* (nothing yet: above) */
        f_dsp = DSP0;
        init_far();
        started = true;
    }
    lf_n = 0;
    print_obj(pargs[0], 0, lf_put);
    tlen = lf_n;
    tin = 0;
    src_id = 0;
    if (f_guard(interp_line))
        on_error_far();
    return NOVALUE;
}
