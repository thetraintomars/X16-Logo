/* emutest.h — markers and stack measurement for x16-kit's emulator
   tools (emutest.sh, emubench.sh, emuprofile.sh, emushot.sh). Part of
   x16-kit, MIT licence; see README.md.

   A program built for testing prints its output between two marker
   lines, and the tools read what x16emu echoes:

     @@BEGIN@@                 the output starts on the next line
     @@RAN@@                   optional: the end of the timed part
     @@STACK c OF r HW h@@     optional: the deepest stack use
     @@END@@                   the output has ended

   Any line that starts and ends with @@ is a marker, never output.

   Use:

     #include "emutest.h"
     int main(void)
     {
         emutest_fill();     // first, if you want the stack report
         emutest_begin();
         ...                 // the program; its output is compared
         emutest_ran();
         emutest_report();
         emutest_frame();    // for emushot.sh
         emutest_end();      // also tells emuprofile.sh it is done
     }

   Settings, defined before the #include:
     EMUTEST_PUTS(s)   how to print a string (default: fputs to stdout,
                       which llvm-mos sends to the KERNAL's CHROUT)
     EMUTEST_CODE      an attribute for the code of emutest_report and
                       emutest_frame, such as a section in banked RAM
                       (default: none)

   On other computers (not __mos__) the stack and emulator parts do
   nothing, so the same program can also be tested natively. */
#ifndef EMUTEST_H
#define EMUTEST_H

#include <stdint.h>
#if defined(__mos__)
#include <cx16.h>   /* cx16_k_rdtim, for emutest_frame */
#endif

#ifndef EMUTEST_PUTS
#include <stdio.h>
#define EMUTEST_PUTS(s) fputs((s), stdout)
#endif
#ifndef EMUTEST_CODE
#define EMUTEST_CODE
#endif

static inline void emutest_begin(void) { EMUTEST_PUTS("@@BEGIN@@\n"); }
static inline void emutest_ran(void) { EMUTEST_PUTS("@@RAN@@\n"); }

#if defined(__mos__)
/* The llvm-mos C soft stack grows down from __stack towards
   __heap_start (the end of the program's variables: this assumes
   nothing uses the C heap, malloc); the 6502 stack (return addresses,
   saved registers) grows down through page 1 from the S register.
   emutest_fill writes a pattern over the unused parts of both, and
   emutest_report finds the lowest byte that changed. */
extern char __heap_start[], __stack[], __rc0[];
#define EMUTEST_FILL 0xA5
#define EMUTEST_HW ((volatile uint8_t *)0x0100)

/* call it as early as possible: what's in use when it runs isn't
   counted. It leaves 32 bytes below the soft stack pointer, and 16
   below the 6502 one, untouched, for its own use. */
static __attribute__((noinline)) void emutest_fill(void)
{
    char *sp = (char *)*(volatile uint16_t *)__rc0;   /* soft stack pointer */
    for (char *p = __heap_start; p < sp - 32; ++p)
        *p = (char)EMUTEST_FILL;
    uint8_t s;
    __asm__ volatile("tsx" : "=x"(s));   /* 6502 stack pointer */
    for (uint8_t i = 0; i < (uint8_t)(s - 16); ++i)
        EMUTEST_HW[i] = EMUTEST_FILL;
}

static EMUTEST_CODE void emutest_putu(uint16_t v)
{
    char b[6];
    uint8_t n = 5;
    b[5] = 0;
    do {
        b[--n] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    EMUTEST_PUTS(b + n);
}

/* @@STACK c OF r HW h@@: c bytes of the C stack's r used at the
   deepest, and h bytes of the 6502 stack's 256 */
static EMUTEST_CODE __attribute__((noinline)) void emutest_report(void)
{
    char *p = __heap_start;
    while (p < __stack && *p == (char)EMUTEST_FILL)
        ++p;
    EMUTEST_PUTS("@@STACK ");
    emutest_putu((uint16_t)(__stack - p));
    EMUTEST_PUTS(" OF ");
    emutest_putu((uint16_t)(__stack - __heap_start));
    uint8_t i = 0;
    while (EMUTEST_HW[i] == EMUTEST_FILL)
        ++i;
    EMUTEST_PUTS(" HW ");
    emutest_putu((uint16_t)(256 - i));
    EMUTEST_PUTS("@@\n");
}

/* n ticks of the KERNAL's 60 Hz clock (it needs interrupts on) */
static EMUTEST_CODE __attribute__((noinline)) void emutest_wait(uint8_t n)
{
    unsigned long t = cx16_k_rdtim();
    while (cx16_k_rdtim() - t < n)
        ;
}

/* x16emu's emulator registers: $9FB5 = 1 records one frame into the
   -gif file, if one is being written (emushot.sh); $9FB9 makes x16emu
   print "User debug 1: $EE" on a line of its own, an end marker easy
   to find even in an instruction trace (emuprofile.sh). Both are
   harmless on a real X16, where nothing is at those addresses.
   emutest_frame waits before asking, so the frame shows everything the
   program has put on the screen (one asked for at once can be a frame
   only partly drawn), and after, so it is taken before the program
   goes on. */
static EMUTEST_CODE __attribute__((noinline)) void emutest_frame(void)
{
    emutest_wait(2);
    *(volatile uint8_t *)0x9FB5 = 1;
    emutest_wait(2);
}
static inline void emutest_exit(void) { *(volatile uint8_t *)0x9FB9 = 0xEE; }
#else
static inline void emutest_fill(void) {}
static inline void emutest_report(void) {}
static inline void emutest_frame(void) {}
static inline void emutest_exit(void) {}
#endif

/* @@END@@, then the profiler's end marker. For a screenshot, call
   emutest_frame before this. */
static inline void emutest_end(void)
{
    EMUTEST_PUTS("@@END@@\n");
    emutest_exit();
}

#endif
