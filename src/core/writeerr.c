/*
 * writeerr.c — a file that couldn't be written is never silent
 * (error.h write_room, write_report). Code bank BANK_WRITEERR (9), through
 * far.c (bank 20 until 2026-12-27, which then had 14 bytes free). The
 * card itself is protected by the HAL (hal.h hal_room).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank9.text" rodata = ".bank9.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/printer.h"
#include "prims/prims.h"
#include "hal/hal.h"

/* "Not enough room on the card for x" (why 0), or hal_fclose's answer:
   "x was cut short: the card is nearly full" (HAL_CUT), "Couldn't write
   all of x" (HAL_WERR), "File x isn't there" (FILE_MISSING) */
static NORETURN void fail(const char *name, uint8_t why)
{
    err_begin();   /* (BSTR: literals would be resident, bank.h) */
    if (why == 0) {
        err_str(BSTR("Not enough room on the card for "));
        err_str(name);
    } else if (why == FILE_MISSING) {
        err_str(BSTR("File "));
        err_str(name);
        err_str(BSTR(" isn't there"));
    } else if (why == FILE_IN_CART) {
        err_str(name);
        err_str(BSTR(" is in the cartridge's library, which can't be changed"));
    } else if (why & HAL_CUT) {
        err_str(name);
        err_str(BSTR(" was cut short: the card is nearly full"));
    } else {
        err_str(BSTR("Couldn't write all of "));
        err_str(name);
    }
    err_throw();
}

BANKED_ENTRY void write_room_impl(const char *name, uint32_t n)
{
    if (!hal_room_for(n))
        fail(name, 0);
}

BANKED_ENTRY void write_report_impl(uint8_t r, obj name, const char *text)
{
    if (!r)
        return;
    if (name != NIL) {
        txt_a[obj_text(name, txt_a)] = 0;
        text = txt_a;
    } else if (!text) {
        text = BSTR("the DRIBBLE file");
    }
    fail(text, r);
}

