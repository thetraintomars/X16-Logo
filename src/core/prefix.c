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
   DRIBBLE ... are taken in (table.c file_name_arg), NIL for none; a word
   (a GC root: eval.c), as its text can be up to HAL_NAME_MAX - 2 (246)
   characters (2026-12-31; a 41-byte array in this bank before). Forth
   inside Logo puts its file names in the same folder (src/forth/lforth.c
   forth_prefix). */
obj prefix_word;
uint8_t prefix_len;   /* its length */

/* name (txt_b, 256 bytes) in the prefix's folder, unless it starts with
   /: moved along, then the prefix's text written in front (obj_text's
   NUL lands where the / goes) */
BANKED_ENTRY void prefix_apply_impl(char *name)
{
    if (prefix_word == NIL || name[0] == '/')
        return;
    uint8_t p = prefix_len, n = (uint8_t)strlen(name);
    if (p + 1 + n > HAL_NAME_MAX)
        err_cant_open(name);
    for (uint8_t i = n + 1; i--;)   /* not memmove: that would be resident */
        name[p + 1 + i] = name[i];
    obj_text(prefix_word, name);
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
    prefix_word = n ? intern(txt_a, n) : NIL;
    prefix_len = n;
    return NOVALUE;
}

static obj prefix_get(void) { return prefix_word; }

/* SETPREFIX (op 0) and PREFIX (op 1), from modstub.c */
BANKED_ENTRY obj prefix_dispatch(uint8_t op)
{
    return op ? prefix_get() : setprefix();
}
