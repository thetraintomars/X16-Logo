/* size_demo.c — a program that converts integers to floats and compares
   floats, to see what float.c saves. Build it twice and compare:

     mos-cx16-clang -Os -o without.prg size_demo.c
     mos-cx16-clang -Os -o with.prg    size_demo.c float.c

   Both print 24690 4000000 11. */
#include <stdio.h>
#include <stdint.h>
volatile int32_t n = 12345;
volatile uint32_t u = 4000000000u;
volatile float a = 1.5f, b = 2.5f;
int main(void)
{
    float f = (float)n, g = (float)u;
    int r = (a < b) + (a <= b) * 2 + (a == b) * 4 + (a != b) * 8 + (a > b) * 16 + (a >= b) * 32;
    printf("%ld %ld %d\n", (long)(f * 2), (long)(g / 1000), r);
    return 0;
}
