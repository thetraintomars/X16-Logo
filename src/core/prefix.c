/*
 * prefix.c — SETPREFIX and PREFIX, and putting a file name in the
 * prefix's folder (table.c file_name_arg, through far.c prefix_apply).
 * Code bank BANK_PREFIX (20): moved from bank 7 (core/repl.c) on
 * 2026-12-27, when the test build's bank 7 was full. The table's 4-bit
 * bank field can't name bank 20, so SETPREFIX and PREFIX have their
 * entries in bank 15 (core/modstub.c), which come here through far.c
 * prefix_op.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank20.text" rodata = ".bank20.rodata"
#endif

#include <string.h>

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/printer.h"
#include "core/word.h"
#include "prims/prims.h"
#include "hal/hal.h"

/* SETPREFIX: a folder that file names given to OPENREAD, LOAD, SAVE,
   DRIBBLE ... are taken in (table.c file_name_arg), "" for none */
static char prefix[HAL_NAME_MAX + 1]
#if defined(HAL_X16)
    __attribute__((section(".bank20.data")))   /* not resident RAM */
#endif
    ;

/* name (txt_b) in the prefix's folder, unless it starts with / */
BANKED_ENTRY void prefix_apply_impl(char *name)
{
    uint8_t p = (uint8_t)strlen(prefix), n = (uint8_t)strlen(name);
    if (p == 0 || name[0] == '/')
        return;
    if (p + 1 + n > HAL_NAME_MAX)
        err_cant_open(name);
    for (uint8_t i = n + 1; i--;)   /* not memmove: that would be resident */
        name[p + 1 + i] = name[i];
    for (uint8_t i = 0; i < p; ++i)
        name[i] = prefix[i];
    name[p] = '/';
}

static obj setprefix(void)
{
    obj x = pargs[0];
    uint8_t n = 0;
    if (x != NIL) {
        if (!is_wordlike(x))
            err_bad_input(x);
        n = obj_text(x, txt_a);
        while (n && txt_a[n - 1] == '/')   /* "games/" is "games" */
            --n;
        if (n > HAL_NAME_MAX - 2)
            err_bad_input(x);
    }
    memcpy(prefix, txt_a, n);
    prefix[n] = 0;
    return NOVALUE;
}

static obj prefix_get(void)
{
    uint8_t n = (uint8_t)strlen(prefix);
    memcpy(txt_a, prefix, n);   /* intern reads it from resident RAM */
    return n ? intern(txt_a, n) : NIL;
}

/* SETPREFIX (op 0) and PREFIX (op 1), from modstub.c */
BANKED_ENTRY obj prefix_dispatch(uint8_t op)
{
    return op ? prefix_get() : setprefix();
}
