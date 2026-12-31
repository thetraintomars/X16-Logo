/*
 * fname.c — file names that can be long (2026-12-31, Tim: names as long
 * as the X16's DOS allows, HAL_NAME_MAX 248 with SETPREFIX's folder):
 * kept as strings in the heap rather than in fixed arrays, as the
 * banks that open files (10 streams, 7 the REPL, 12 SAVE) are full and
 * the C stack is small in Logo with Forth. Code bank BANK_FNAME (24),
 * through far.c's stubs.
 *
 *   name_string(s)      the NUL-ended name s (low RAM) as a string
 *   file_path(h, buf)   hal.h: open stream h's path into buf (streams.c
 *                       keeps them in stream_path), for the X16 HAL to
 *                       open the file again
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank24.text" rodata = ".bank24.rodata"
#endif

#include "core/bank.h"
#include "core/heap.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"

BANKED_ENTRY obj name_string_b(const char *s)
{
    uint16_t n = 0;
    while (s[n])
        ++n;
    return str_new(s, n);
}

BANKED_ENTRY uint8_t file_path_b(int8_t h, char *buf)
{
    return stream_path[h] == NIL ? 0 : str_copy(stream_path[h], buf);
}
