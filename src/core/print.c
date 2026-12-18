/*
 * print.c — PRINT / SHOW formatting of any value. Runs from code bank
 * BANK_DATA2; print_obj (far.c) is the resident entry point, so code in
 * any bank can print.
 *
 * Not recursive: C recursion on the 6502 is limited by its 256-byte
 * hardware stack. For each list or array being printed, the rest of it
 * waits on the evaluator stack (banked RAM):
 *
 *   [rest of list][PR_LIST]  or  [PR_LIST_NB]  (top-level list, PRINT:
 *                                              no brackets)
 *   [array][next index][PR_ARRAY]
 *
 * Lists and arrays nested deeper than PRINT_DEPTH print as "...", which
 * keeps a list made circular with .SETFIRST from printing forever.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank6.text" rodata = ".bank6.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/memmap.h"
#include "core/printer.h"
#include "core/stack.h"
#include "core/word.h"

#define PRINT_DEPTH 100
#define PR_LIST    FIXC(1)
#define PR_LIST_NB FIXC(2)
#define PR_ARRAY   FIXC(3)

obj array_item_impl(obj arr, uint16_t i);   /* prims/array.c, same bank */

#if defined(HAL_X16)
#define pbuf ((char *)PBUF)   /* golden RAM (memmap.h): keeps resident RAM */
#else
static char pbuf[WORD_MAX + 1];
#endif

BANKED_ENTRY void print_obj_impl(obj o, bool brackets, putc_fn put)
{
    uint16_t base = sp;
    uint8_t depth = 0;
    for (;;) {
        /* print o, then carry on with the innermost unfinished list */
        if (is_list(o) || is_array(o)) {
            if (depth >= PRINT_DEPTH) {
                put('.');
                put('.');
                put('.');
            } else if (is_array(o)) {
                put('{');
                if (array_len(o) == 0) {
                    put('}');
                } else {
                    spush(o);
                    spush(mkfix(1));
                    spush(PR_ARRAY);
                    ++depth;
                    o = array_item_impl(o, 0);
                    continue;
                }
            } else {
                bool br = brackets || sp != base;   /* PRINT drops the outer pair */
                if (br)
                    put('[');
                if (o == NIL) {
                    if (br)
                        put(']');
                } else {
                    spush(cdr(o));
                    spush(br ? PR_LIST : PR_LIST_NB);
                    ++depth;
                    o = car(o);
                    continue;
                }
            }
        } else {
            uint8_t n = obj_text(o, pbuf);
            if (n == 0 && put == err_putc) {   /* an error message: the */
                put('|');                      /* empty word as || (UCBLogo) */
                put('|');
            }
            for (uint8_t i = 0; i < n; ++i)
                put(pbuf[i]);
        }
        /* the next member of the innermost open list or array, closing
           those that are finished */
        for (;;) {
            if (sp == base)
                return;
            obj k = sget(sp - 1);
            if (k == PR_ARRAY) {
                obj a = sget(sp - 3);
                uint16_t i = (uint16_t)fixval(sget(sp - 2));
                if (i < array_len(a)) {
                    put(' ');
                    sset(sp - 2, mkfix((int16_t)(i + 1)));
                    o = array_item_impl(a, i);
                    break;
                }
                sp -= 3;
                put('}');
            } else {
                obj rest = sget(sp - 2);
                if (rest != NIL) {
                    put(' ');
                    sset(sp - 2, cdr(rest));
                    o = car(rest);
                    break;
                }
                sp -= 2;
                if (k == PR_LIST)
                    put(']');
            }
            --depth;
        }
    }
}
