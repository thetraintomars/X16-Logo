/* sum.c — the emutest example: reads whole numbers, one a line, from
   TEST.IN on the SD card and prints each running total. Built normally
   it reads the same file, so the tests also show how a program reads
   its input. Build: see ../README.md. */
#include <cbm.h>
#include <stdio.h>
#include <stdlib.h>

#include "../emutest.h"

/* the KERNAL's status after the last byte: end of file (or an error).
   It must be kept, because switching the output to the screen and back
   clears it. */
static uint8_t at_end;

/* one line of TEST.IN into buf (without its end), or 0 at the end */
static int read_line(char *buf, int size)
{
    int n = 0;
    while (!at_end) {
        char c = (char)cbm_k_chrin();
        at_end = cbm_k_readst();
        if (c == '\r' || c == '\n') {
            if (n)
                break;
        } else if (n < size - 1) {
            buf[n++] = c;
        }
    }
    buf[n] = 0;
    return n;
}

int main(void)
{
    emutest_fill();
    emutest_begin();
    cbm_k_setlfs(2, 8, 2);
    cbm_k_setnam("TEST.IN,S,R");
    if (cbm_k_open() || (cbm_k_chkin(2), cbm_k_readst())) {
        cbm_k_clrch();
        cbm_k_close(2);
        printf("no TEST.IN\n");
    } else {
        long total = 0;
        char line[40];
        while (read_line(line, sizeof line)) {
            cbm_k_clrch();   /* print to the screen, then read on */
            total += atol(line);
            printf("%ld\n", total);
            cbm_k_chkin(2);
        }
        cbm_k_clrch();
        cbm_k_close(2);
    }
    emutest_ran();
    emutest_report();
    emutest_frame();   /* the screen for emushot.sh */
    emutest_end();
    return 0;
}
