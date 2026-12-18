/*
 * print.c — PRINT / SHOW formatting of any value. Runs from code bank
 * BANK_EXTRA (bank 6 until it filled, 2026-12-18); print_obj (far.c) is the resident entry point, so code in
 * any bank can print.
 *
 * Not recursive: C recursion on the 6502 is limited by its 256-byte
 * hardware stack. For each list or array being printed, the rest of it
 * waits on the evaluator stack (banked RAM):
 *
 *   [rest of list][members so far][PR_LIST]  or  [PR_LIST_NB]
 *                                    (top-level list, PRINT: no brackets)
 *   [array][next index][PR_ARRAY]
 *
 * PR_LIMITS (PRINT, SHOW, TYPE) applies PRINTDEPTHLIMIT, PRINTWIDTHLIMIT
 * and FULLPRINTP; PR_FULL (PO, SAVE) always puts bars around a word
 * that would not read back as itself.
 *
 * Lists and arrays nested deeper than PRINT_DEPTH print as "...", which
 * keeps a list made circular with .SETFIRST from printing forever.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank20.text" rodata = ".bank20.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/memmap.h"
#include "core/printer.h"
#include "core/stack.h"
#include "core/word.h"

#define PRINT_DEPTH 100
#define PR_LIST    FIXC(1)   /* (PR_BRACKETS etc. are printer.h's) */
#define PR_LIST_NB FIXC(2)
#define PR_ARRAY   FIXC(3)

obj array_item(obj arr, uint16_t i);   /* far.c: prims/array.c is in bank 6 */

#if defined(HAL_X16)
#define pbuf ((char *)PBUF)   /* golden RAM (memmap.h): keeps resident RAM */
#else
static char pbuf[WORD_MAX + 1];
#endif

/* a word that would not read back as itself: FULLPRINTP's bars */
static bool needs_bars(const char *t, uint8_t n)
{
    if (n == 0)
        return true;
    for (uint8_t i = 0; i < n; ++i)
        for (const char *b = BSTR(" \t\n+-*/=<>()[]{};\"~|:?"); *b; ++b)
            if (t[i] == *b)
                return true;
    return false;
}

/* PRINTDEPTHLIMIT / PRINTWIDTHLIMIT: a whole number from 0 up, else -1
   (no limit), as UCBLogo ignores other values */
static int16_t limit_var(const char *name)
{
    obj b = word_find_bind(intern_cstr(name));
    obj v = b == NIL ? NIL : node_a(b);
    return (v & 0x8000u) && fixval(v) >= 0 ? fixval(v) : -1;
}

BANKED_ENTRY void print_obj_impl(obj o, uint8_t how, putc_fn put)
{
    uint16_t base = sp;
    uint8_t depth = 0;
    bool brackets = how & PR_BRACKETS;
    int16_t dlim = PRINT_DEPTH, wlim = -1;
    bool bars = how & PR_FULL;
    if (how & PR_LIMITS) {
        int16_t d = limit_var(BSTR("printdepthlimit"));
        if (d >= 0 && d < PRINT_DEPTH)
            dlim = d;
        wlim = limit_var(BSTR("printwidthlimit"));
        if (wlim == 0)
            wlim = -1;   /* UCBLogo: 0 doesn't cut lists */
        obj b = word_find_bind(intern_cstr(BSTR("fullprintp")));
        if (b != NIL && is_word(node_a(b)) && word_canon(node_a(b)) == w_true)
            bars = true;
    }
    /* PRINT's own list (no brackets) doesn't count as a level */
    uint8_t nb = !brackets && is_list(o) && o != NIL;
    for (;;) {
        /* print o, then carry on with the innermost unfinished list */
        if ((int16_t)(depth - (depth ? nb : 0)) >= dlim && sp != base) {
            put('.');
            put('.');
            put('.');
        } else if (dlim == 0 && (brackets || !is_list(o))) {
            put('.');
            put('.');
            put('.');
        } else if (is_list(o) || is_array(o)) {
            if (is_array(o)) {
                put('{');
                if (array_len(o) == 0) {
                    put('}');
                } else {
                    spush(o);
                    spush(mkfix(1));
                    spush(PR_ARRAY);
                    ++depth;
                    o = array_item(o, 0);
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
                    spush(mkfix(1));
                    spush(br ? PR_LIST : PR_LIST_NB);
                    ++depth;
                    o = car(o);
                    continue;
                }
            }
        } else {
            uint8_t n = obj_text(o, pbuf);
            bool bar = is_word(o) && (bars ? needs_bars(pbuf, n)
                                           : n == 0 && put == err_putc);
            if (bar)   /* also an error message's empty word (UCBLogo) */
                put('|');
            for (uint8_t i = 0; i < n; ++i)
                put(pbuf[i]);
            if (bar)
                put('|');
        }
        /* the next member of the innermost open list or array, closing
           those that are finished */
        for (;;) {
            if (sp == base)
                return;
            obj k = sget(sp - 1);
            obj a = sget(sp - 3);
            uint16_t i = (uint16_t)fixval(sget(sp - 2));
            bool more = k == PR_ARRAY ? i < array_len(a) : a != NIL;
            if (more && wlim >= 0 && i >= (uint16_t)wlim) {
                put(' ');
                put('.');
                put('.');
                put('.');
                more = false;
            }
            if (more) {
                put(' ');
                sset(sp - 2, mkfix((int16_t)(i + 1)));
                if (k == PR_ARRAY) {
                    o = array_item(a, i);
                } else {
                    sset(sp - 3, cdr(a));
                    o = car(a);
                }
                break;
            }
            sp -= 3;
            if (k == PR_ARRAY)
                put('}');
            else if (k == PR_LIST)
                put(']');
            --depth;
        }
    }
}
