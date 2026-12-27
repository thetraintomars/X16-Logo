/* main.c — resident: loads the two code banks from BANKS.BNK and calls
   into them. The x16-kit/banks example; it prints its results between
   emutest.h's markers, so ../../emutest/emutest.sh can test it. */
#include <stdio.h>

#include "../../emutest/emutest.h"
#include "../bankload.h"
#include "far.h"

#if defined(BAD)
/* breaks rule 2 on purpose: a resident function calling a bank
   directly, without a FAR wrapper. check_banks.py must refuse it. */
__attribute__((noinline)) uint32_t bad(void) { return square_in_bank(3); }
#endif

int main(void)
{
    emutest_fill();
    emutest_begin();
    if (!bank_load("BANKS.BNK", 8, 1, 2, "EX")) {
        puts("can't load BANKS.BNK");
    } else {
        printf("%lu\n", (unsigned long)square(12));
        printf("%lu\n", (unsigned long)sum_of_squares(10));
#if defined(BAD)
        printf("%lu\n", (unsigned long)bad());
#endif
    }
    emutest_ran();
    emutest_report();
    emutest_end();
    return 0;
}
