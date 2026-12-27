/* words.c — code bank 2: prints a number in words, from tables kept
   in this bank (named constants follow the pragma; the string
   literals in them do not, so the words are arrays of their own) */
#pragma clang section text = ".bank2.text" rodata = ".bank2.rodata"
#include <stdio.h>

#include "../banks.h"
#include "far.h"

static const char digits[10][6] = {"zero", "one", "two", "three", "four",
                                   "five", "six", "seven", "eight", "nine"};

BANKED_ENTRY void say_in_bank(uint32_t n)
{
    char buf[11];
    uint8_t k = 0;
    do {
        buf[k++] = (char)(n % 10);
        n /= 10;
    } while (n);
    while (k) {
        /* printf is resident, and reads the words before it returns,
           while this bank is still mapped */
        fputs(digits[(uint8_t)buf[--k]], stdout);
        putchar(k ? ' ' : '\n');
    }
    fputs(BSTR("(said in bank 2)\n"), stdout);
}
