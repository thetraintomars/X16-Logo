/*
 * setup.c — the part of start-up that runs after the code banks are
 * loaded: the evaluator's registers, the permanent words, a binding for
 * each primitive, the turtle. Code bank BANK_SETUP: it runs once, so it
 * shouldn't take low RAM (init.c, resident, loads the banks and calls
 * this through far.c logo_setup). Everything it calls restores the RAM
 * bank, so it is safe to run from a bank.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank13.text" rodata = ".bank13.rodata"
#endif

#include "core/bank.h"
#include "core/eval.h"
#include "core/word.h"
#include "prims/prims.h"

void turtle_start(void);   /* far.c */

#if defined(HAL_X16)
#include <cbm.h>
/* x16/system.c: set here, at the end of start-up, so the code that
   sets it takes no low RAM */
extern bool logo_started;
/* Read the drive's status once. At power-on it holds a message (73,
   CMDR-DOS ...) that the first DOS command could read as an error:
   loading LOGO.PRG from the SD card reads it, starting from the
   cartridge doesn't. A precaution (2026-12-20): the FILES failure seen
   on the cartridge then was an empty listing's status (x16/dir.c). */
static void drive_status_clear(void)
{
    cbm_k_setnam("");
    cbm_k_setlfs(15, 8, 15);
    if (cbm_k_open())
        return;
    cbm_k_chkin(15);
    while (!(cbm_k_readst() & 0x40) && cbm_k_chrin() != 0x0D)
        ;
    cbm_k_clrch();
    cbm_k_close(15);
}
#endif

BANKED_ENTRY void logo_setup_impl(void)
{
    eval_init();
    words_init();
    prims_init();
    turtle_start();
#if defined(HAL_X16)
    drive_status_clear();
    logo_started = true;
#endif
}
