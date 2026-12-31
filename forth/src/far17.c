/* far17.c — X16 Forth's far memory words, part of Forth's core: in bank
   FAR_BANK (17 in FORTH.PRG, with the file system's words; its sections
   are .ffar, forth.ld), reached from bank 5's dispatch (S_FARALLOT,
   S_FARUNUSED: fcore.c's b_far_word) and from MARKER (b_far_back). Tim, 2026-12-29: "if someone is using
   the 2MB machine they will want to have all of it and not just through
   assembly routines".

   A far address is a double cell: byte offset o of RAM bank b is
   b * 8192 + o, so a far address counts on across the banks (M+ and D+
   step through it). One whose high cell is 0 is an ordinary address
   (data space, the fast area, any RAM below $A000), so FAR-MOVE and FAR-FILL
   work on all three: `addr 0` (or S>D) makes one.

     FAR-BUFFER: ( u "name" -- )  u bytes of far memory, from the
                         banks the system isn't using (fbank.c's
                         allocator); name gives their far address
                         ( -- fa ). Each buffer follows the last, so
                         two in a row are one run of bytes. As BUFFER:,
                         the bytes aren't cleared. -8 if there's no room.
     FAR@ ( fa -- x ), FAR! ( x fa -- )    a cell (low byte first, as @)
     FAR-C@ ( fa -- c ), FAR-C! ( c fa -- )  a byte
     FAR-MOVE ( fa1 fa2 u -- )  u bytes from fa1 to fa2 (as MOVE: they may
                             overlap)
     FAR-FILL ( fa u c -- )     u bytes at fa set to c
     FAR-UNUSED ( -- ud )    the far bytes still free (2 MB: about 1.8 MB)

   MARKER gives back the far memory made after it. FAR-BUFFER: is Forth
   (far_prelude), over (FAR-ALLOT) ( u -- fa ). FAR@ FAR! FAR-C@ FAR-C! FAR-MOVE and
   FAR-FILL are kernel words (kernel.s) over resident.s's r_ffetch and the
   rest: they map other banks at $A000, where this code runs, a byte at
   a time (FAR-MOVE about 70 cycles a byte); the handing out is here: far memory starts at bank
   FIXED_BANKS, offset 0 (fbank.c's bank_init). The words were F@ F! FC@ FC! FMOVE
   FFILL until 2026-12-31: renamed so that Forth 2012's Floating-Point
   word set, whose F@ and F! are for floats, could come in later
   (docs/FORTH.md, "Later: floating point"). */
#pragma clang section text = ".ffar.text" rodata = ".ffar.rodata"

#include <stdbool.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"

__attribute__((section(".ffar.rodata.far_prelude"))) const char far_prelude[] =
    ": far-buffer: (far-allot) 2constant ;\n";

/* bank_used's bits (fbank.c): bank b taken, or set it */
static bool taken(uint8_t b) { return bank_used[b >> 3] & (uint8_t)(1u << (b & 7)); }
static void mark(uint8_t b, bool on)
{
    if (on)
        bank_used[b >> 3] |= (uint8_t)(1u << (b & 7));
    else
        bank_used[b >> 3] &= (uint8_t)~(1u << (b & 7));
}

/* n far bytes at far_hb:far_ho: true, and far memory's next byte moves past them; or
   false if the banks they need aren't free */
static uint8_t far_allot(uint16_t n)
{
    uint16_t t = (uint16_t)(far_ho + (n & 0x1FFF));
    uint16_t nb = (uint16_t)(far_hb + (n >> 13) + (t >> 13)); /* the new far_hb */
    uint16_t last = (uint16_t)(nb + ((t & 0x1FFF) != 0));     /* banks needed: below last */
    if (last > bank_top)
        return false;
    for (uint16_t b = far_end; b < last; b++)
        if (taken((uint8_t)b))
            return false;
    for (; far_end < last; far_end++)
        mark(far_end, true);
    far_hb = (uint8_t)nb;
    far_ho = t & 0x1FFF;
    return true;
}

/* far memory back to bank hb offset ho (MARKER's, from bank 3:
   fcore.c's b_far_back), the banks past it given back */
BANKED_ENTRY void far_back(uint8_t hb, uint16_t ho)
{
    if (hb > far_hb || (hb == far_hb && ho >= far_ho))
        return;
    far_hb = hb;
    far_ho = ho;
    uint8_t last = (uint8_t)(hb + (ho != 0));
    while (far_end > last)
        mark(--far_end, false);
}

/* the banks far memory could still reach: those from far_hb up to
   far_end, and the free banks after (FAR-UNUSED: this * 8192 - far_ho) */
static uint8_t far_room(void)
{
    uint8_t b = far_end;
    while (b < bank_top && !taken(b))
        b++;
    return (uint8_t)(b - far_hb);
}

/* a double on the data stack: high cell on top */
static void push_d(uint32_t u)
{
    push((uint16_t)u);
    push((uint16_t)(u >> 16));
}

BANKED_ENTRY void far_word(uint8_t id)
{
    uint16_t v;
    switch (id) {
    case S_FARALLOT: { /* ( u -- fa ) */
        uint8_t hb = far_hb;
        v = far_ho;
        if (!far_allot(pop()))
            f_abort(ERR_DATAFULL);
        push((uint16_t)((uint16_t)hb << 13 | v)); /* (int is 16 bits: unsigned) */
        push(hb >> 3);
        break;
    }
    case S_FARUNUSED:
        push_d(((uint32_t)far_room() << 13) - far_ho);
        break;
    }
}
