/* fbank.c — X16 Forth's bank allocator (resident). The RAM banks past
   the fixed ones (forth.h FIXED_BANKS: the KERNAL's bank 0, the system
   and code banks, data space, the headers) are handed out as they are
   asked for, a run of n banks in a row, and given back: the system's
   scratch (EDIT's text, the sprite images parked while EDIT's screen is
   up, the prompt's history, DIR's names) asks here instead of owning
   bank numbers, taking the highest free run (last fit), while Forth's
   far memory (FAR-BUFFER:, far17.c) grows up from the first free bank,
   so the two meet only when the machine is full. All of the machine's
   banks: 64 on 512 KB, up to 256 on 2 MB (get_numbanks; bank 255 the
   last a byte can name, so bank_top stops at 255).

   Far memory is one run of bytes, bank b's at b * 8192 + offset (a
   "far address", a double cell in Forth): its next free byte is bank
   far_hb, offset far_ho, and far_end is the first bank past those
   claimed. far17.c (bank 17) hands far memory out through bank_used's
   bits, MARKER keeps far_hb and far_ho, and far17.c's far_back gives
   the banks after them back. The bytes are resident.s's (r_ffetch and
   the rest: they map the banks). */
#include <cx16.h>
#include <stdint.h>

#include "forth.h"

uint8_t bank_top; /* banks in the machine (64 .. 255): 0 .. bank_top - 1 */
uint8_t bank_used[32]; /* a bit a bank: in use (far17.c reads and sets it too) */
uint8_t far_hb;    /* far memory's next free byte: bank far_hb, */
uint16_t far_ho;   /*   offset far_ho (0-8191) */
uint8_t far_end;   /* the first bank past far memory's */

static bool taken(uint8_t b) { return bank_used[b >> 3] & (uint8_t)(1u << (b & 7)); }
static void mark(uint8_t b, bool on)
{
    if (on)
        bank_used[b >> 3] |= (uint8_t)(1u << (b & 7));
    else
        bank_used[b >> 3] &= (uint8_t)~(1u << (b & 7));
}

void bank_init(void)
{
    uint16_t n = get_numbanks();
    bank_top = n > 255 ? 255 : (uint8_t)n;
    for (uint8_t b = 0; b < FIXED_BANKS; b++)
        mark(b, true);
    far_end = FIXED_BANKS;
    far_hb = FIXED_BANKS;
    far_ho = 0;
}

/* n banks in a row, the highest free run: the first's number, or 0 if
   there aren't n free */
__attribute__((noinline)) uint8_t bank_alloc(uint8_t n)
{
    uint8_t run = 0;
    for (uint8_t b = (uint8_t)(bank_top - 1); b >= FIXED_BANKS; b--) {
        run = taken(b) ? 0 : (uint8_t)(run + 1);
        if (run == n) {
            for (uint8_t k = b; k < b + n; k++)
                mark(k, true);
            return b;
        }
    }
    return 0;
}

__attribute__((noinline)) void bank_free(uint8_t first, uint8_t n)
{
    for (uint8_t k = 0; k < n; k++)
        mark((uint8_t)(first + k), false);
}

/* how many banks are free */
uint8_t banks_free(void)
{
    uint8_t n = 0;
    for (uint8_t b = FIXED_BANKS; b < bank_top; b++)
        n = (uint8_t)(n + !taken(b));
    return n;
}

/* EDIT's 5 banks (text and clipboard: x16-kit/edit, edit_config.h), on
   the first EDIT, kept */
uint8_t forth_edit_bank(void)
{
    static uint8_t b;
    if (!b && !(b = bank_alloc(5)))
        f_abort(ERR_DATAFULL);
    return b;
}
