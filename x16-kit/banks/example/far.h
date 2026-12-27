/* far.h — the example's banked functions and their resident
   wrappers. */
#include <stdint.h>

#define BANK_MATHS 1
#define BANK_WORDS 2

/* bank 1 (maths.c) */
uint32_t square_in_bank(uint16_t x);
uint32_t sum_of_squares_in_bank(uint16_t n);
/* bank 2 (words.c) */
void say_in_bank(uint32_t n);

/* resident (far.c): call these from anywhere */
uint32_t square(uint16_t x);
uint32_t sum_of_squares(uint16_t n);
void say(uint32_t n);
