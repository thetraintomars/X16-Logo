/* maths.c — code bank 1 */
#pragma clang section text = ".bank1.text" rodata = ".bank1.rodata"
#include "../banks.h"
#include "far.h"

BANKED_ENTRY uint32_t square_in_bank(uint16_t x) { return (uint32_t)x * x; }

/* calls its own bank's function directly (rule 1 of banks.h allows a
   call into resident code, and code in the same bank is mapped) */
BANKED_ENTRY uint32_t sum_of_squares_in_bank(uint16_t n)
{
    uint32_t s = 0;
    for (uint16_t i = 1; i <= n; ++i)
        s += square_in_bank(i);
    say(s);   /* bank 2, through its resident wrapper (rule 3) */
    return s;
}
