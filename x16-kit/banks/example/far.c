/* far.c — resident: one FAR wrapper for each banked function that
   other banks or resident code call. Each is named in
   banks_config.py's ALLOWED. */
#include "../banks.h"
#include "far.h"

FAR_WRAPPER uint32_t square(uint16_t x) { return FAR(BANK_MATHS, square_in_bank(x)); }
FAR_WRAPPER uint32_t sum_of_squares(uint16_t n)
{
    return FAR(BANK_MATHS, sum_of_squares_in_bank(n));
}
FAR_WRAPPER void say(uint32_t n) { FARV(BANK_WORDS, say_in_bank(n)); }
