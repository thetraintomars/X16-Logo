/* main.c — X16 Logo entry point.
 *
 *   X16:   LOGO.PRG runs the Logo REPL; SELFTEST.PRG (built with
 *          -DLOGO_SELFTEST) runs the hardware smoke test.
 *   host:  ./logo runs the REPL on stdin/stdout; ./logo --selftest runs
 *          the smoke test.
 */
#include <string.h>

#include "core/module.h"
#include "core/bank.h"
#include "core/repl.h"
#include "hal/hal.h"

/* The test build's end-of-run reports run once, after the program, and
   call only resident code (and the KERNAL): on the X16 they sit in code bank 1 (called
   through FARV) to keep the test build's low RAM close to the real
   one's. */
#if defined(HAL_X16) && defined(LOGO_TEST_FILE)
#define REPORT_CODE __attribute__((section(".bank20.text"), noinline))   /* (bank 1 was full) */
#else
#define REPORT_CODE
#endif
#if defined(HAL_HOST)
#include <stdlib.h>
#endif
#include "selftest.h"

[[maybe_unused]] static int run_selftest(void)
{
    uint8_t failures = selftest_run();
#if defined(HAL_X16)
    con_puts("PRESS ANY KEY\n");
    /* wait up to 10 s so unattended emulator runs still finish */
    for (uint16_t t = 0; t < 10 * HAL_TICKS_PER_SEC; ++t) {
        if (con_poll() >= 0)
            break;
        hal_wait_ticks(1);
    }
#endif
    return failures ? 1 : 0;
}

/* "screen XXXXXXXX" after a test run if anything was drawn, so golden
   tests check pictures too (same checksum on the host and the X16) */
[[maybe_unused]] static REPORT_CODE void print_sum(const char *what, uint32_t sum)
{
    if (!sum)
        return;
    con_puts(what);
    for (int8_t sh = 28; sh >= 0; sh -= 4)
        con_putc("0123456789abcdef"[(sum >> sh) & 15]);
    con_putc('\n');
}

/* ... and "sound XXXXXXXX" if anything was played (snd_checksum) */
[[maybe_unused]] static REPORT_CODE void print_screen_sum(void)
{
    print_sum("screen ", gfx_checksum());
    print_sum("sound ", snd_checksum());
}

#if defined(LOGO_TEST_FILE)
/* the test build's markers and stack high-water marks for the emulator
   tools (x16-kit/emutest): its report runs in bank 20, through FARV */
#define EMUTEST_PUTS(str) con_puts(str)
#define EMUTEST_CODE REPORT_CODE
#include "../x16-kit/emutest/emutest.h"
#endif

#if defined(LOGO_TEST_FILE)
/* the FAR wrapper for the reports (bank.h rule 2; tools/banks_config.py names it
   in ALLOWED, so it must stay out of line) */
static __attribute__((noinline)) void test_reports(void)
{
    FARV(BANK_EXTRA, emutest_report());
    FARV(BANK_EXTRA, print_screen_sum());
#if defined(HAL_X16)
    /* the last frame for emushot.sh's -gif file, if one is being
       recorded; harmless otherwise. After @@RAN@@, so benchmarks don't
       include the wait. */
    FARV(BANK_EXTRA, emutest_frame());
#endif
}
#endif

#if defined(HAL_X16)
#include <cbm.h>
/* why start-up failed: main prints it after hal_shutdown, through the
   KERNAL onto BASIC's screen, as hal_shutdown clears ours (it used to
   be printed on ours and wiped at once). Upper case: BASIC's screen is
   PETSCII. */
static const char *exit_msg;
#define START_FAILED(x16_msg, host_msg) (exit_msg = (x16_msg))
#else
#define START_FAILED(x16_msg, host_msg) con_puts(host_msg)
#endif

[[maybe_unused]] static int run_logo(void)
{
#if defined(LOGO_TEST_FILE)
    emutest_fill();   /* first: what's in use now isn't counted */
#endif
    switch (logo_init()) {
    case LOGO_INIT_NO_MEMORY:
        START_FAILED("X16 LOGO NEEDS AT LEAST 336 KB OF BANKED RAM\r",
                     "X16 Logo needs at least 336 KB of banked RAM\n");
        return 1;
    case LOGO_INIT_NO_CODE:
        START_FAILED("CAN'T LOAD LOGO.BNK - KEEP IT NEXT TO LOGO.PRG\r",
                     "Can't load LOGO.BNK - keep it next to LOGO.PRG\n");
        return 1;
    }
#if defined(LOGO_TEST_FILE)
    emutest_begin();
#endif
    module_setup();   /* LOGO.CFG: modules left out, and what it says */
    repl_run();
#if defined(LOGO_TEST_FILE)
    emutest_ran();   /* end of the timed part (emubench.sh) */
    test_reports();   /* @@STACK@@, screen and sound sums, the last frame */
#if defined(HAL_X16)
    hal_wait_ticks(60);
#endif
    emutest_end();   /* @@END@@, then x16emu's "User debug 1: $EE" */
#elif defined(HAL_HOST)
    if (getenv("LOGO_SCREENSUM"))
        print_screen_sum();
#endif
    return 0;
}

#if defined(HAL_HOST)
#include <stdio.h>
#include <stdlib.h>

#include "core/heap.h"

int main(int argc, char **argv)
{
    hal_init();
    int rc = (argc > 1 && strcmp(argv[1], "--selftest") == 0) ? run_selftest() : run_logo();
    if (getenv("LOGO_PROFILE"))
        fprintf(stderr,
                "node reads %lu  writes %lu  allocs %lu  stack %lu  prims %lu  "
                "user calls %lu  treeify %lu  gc %u\n",
                prof.node_rd, prof.node_wr, prof.alloc, prof.stack, prof.prim,
                prof.user_call, prof.treeify, gc_count());
    hal_shutdown();
    return rc;
}
#else
int main(void)
{
    hal_init();
#if defined(LOGO_SELFTEST)
    int rc = run_selftest();
#else
    int rc = run_logo();
#endif
    hal_shutdown();
#if !defined(LOGO_SELFTEST)
    if (exit_msg)
        for (const char *p = exit_msg; *p; ++p)
            cbm_k_chrout((uint8_t)*p);
#endif
    return rc;
}
#endif
