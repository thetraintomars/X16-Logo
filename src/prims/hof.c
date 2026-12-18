/*
 * hof.c — MAP MAP.SE FILTER FIND REDUCE: FOREACH's variants that collect
 * what the template gives (UCBLogo has them in its Logo library; here
 * they are primitives, about twice as fast). Code bank BANK_SORT (18),
 * through hof (far.c) from FOREACH's loop in loops.c, which does the
 * rest: the data lists (words as lists of characters), # and ?REST, and
 * calling the template between steps. examples/hof.lg has them written
 * in Logo, to read.
 *
 * The variant is the table entry's bank byte (prims.def CTRLK): 1 MAP,
 * 2 MAP.SE, 3 FILTER, 4 FIND, 5 REDUCE (0 is FOREACH itself). loops.c
 * keeps it in FOREACH's f6 with the number of data lists: n + 256 x
 * (variant + 8 if the first data input was a word). f8 holds what has
 * been collected, newest first (reversed at the end): MAP's results,
 * FILTER's and FIND's members (the member being tested is put on before
 * the call and taken off again if the test says FALSE), REDUCE's value
 * so far.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank18.text" rodata = ".bank18.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/printer.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

#define FIELD(i) ((uint16_t)(sp - 1 - (i)))
#define F1 2    /* the template */
#define F3 4    /* # */
#define F6 7    /* n and the variant */
#define F8 10   /* collected */

enum { V_MAP = 1, V_MAPSE, V_FILTER, V_FIND, V_REDUCE };

static obj get(uint8_t i) { return stack_field(i); }
static void put(uint8_t i, obj v) { sset(FIELD(i), v); }
static uint8_t variant(void) { return (uint8_t)((uint16_t)fixval(get(F6)) >> 8); }

/* a word as the list of its characters */
static obj chars(obj w)
{
    uint8_t len = obj_text(w, txt_a);
    obj l = NIL;
    PROTECT(l);
    while (len)
        l = cons(word_from_text(txt_a + --len, 1), l);
    UNPROTECT(1);
    return l;
}

/* true if v is TRUE, false if FALSE, else an error */
static bool truth(obj v)
{
    obj c = v != NOVALUE && is_word(v) ? word_canon(v) : NIL;
    if (c != w_true && c != w_false)
        err_bad_input(v == NOVALUE ? get(F1) : v);
    return c == w_true;
}

/* a list of words (newest first) as one word */
static obj join(obj l)
{
    uint8_t len = 0;
    for (obj r = l; r != NIL; r = cdr(r)) {
        obj w = car(r);
        if (!is_wordlike(w))
            err_bad_input(w);
        uint8_t m = obj_text(w, txt_b);
        if (len + m > 255)
            err_bad_input(w);
        /* newest first: move what we have up, this one in front */
        for (uint8_t i = len; i > 0; --i)
            txt_a[i - 1 + m] = txt_a[i - 1];
        for (uint8_t i = 0; i < m; ++i)
            txt_a[i] = txt_b[i];
        len = (uint8_t)(len + m);
    }
    return word_from_text(txt_a, len);
}

static obj reversed(obj l)
{
    obj r = NIL;
    PROTECT(l);
    PROTECT(r);
    for (; l != NIL; l = cdr(l))
        r = cons(car(l), r);
    UNPROTECT(2);
    return r;
}

BANKED_ENTRY obj hof_impl(uint8_t op, obj v)
{
    switch (op) {
    case HOF_START: {
        /* MAP template data ...: FOREACH's order is data ..., template.
           Outputs the variant flags for f6. */
        uint8_t k = prims[cur_prim].bank;
        obj t = pargs[0];
        uint8_t n = (uint8_t)(pargc - 1);
        for (uint8_t i = 0; i < n; ++i)
            pargs[i] = pargs[i + 1];
        pargs[n] = t;
        uint8_t flags = k;
        if (is_wordlike(pargs[0]) && (k == V_MAP || k == V_FILTER))
            flags |= 8;   /* the output is a word too */
        put(F8, NIL);
        if (k == V_REDUCE) {
            /* from the right: the last member, then each one before it
               (FOREACH goes through them backwards) with the value so far */
            obj d = pargs[0];
            if (is_wordlike(d))
                d = chars(d);
            if (!is_list(d) || d == NIL)
                err_bad_input(pargs[0]);
            d = reversed(d);
            put(F8, car(d));
            pargs[0] = cdr(d);
        }
        return mkfix(flags);
    }
    case HOF_CALL:
        /* before the template's call: how many inputs it gets */
        switch (variant() & 7) {
        case V_FILTER:
        case V_FIND:
            put(F8, cons(pargs[0], get(F8)));   /* the member it tests */
            break;
        case V_REDUCE:
            pargs[1] = get(F8);
            pargc = 2;
            break;
        }
        return mkfix(pargc);
    case HOF_TAKE: {
        /* after it: v is its value. Outputs TRUE when done (FIND) */
        uint8_t k = variant() & 7;
        if (k == V_FILTER || k == V_FIND) {
            if (truth(v)) {
                if (k == V_FIND) {
                    put(F8, car(get(F8)));   /* the output */
                    return w_true;
                }
                return NIL;
            }
            put(F8, cdr(get(F8)));
            return NIL;
        }
        if (v == NOVALUE) {
            /* "[print ?] didn't output to map": the template as SHOW
               shows it, as UCBLogo's library did */
            err_begin();
            err_code = 5;
            err_obj(get(F1));
            err_str(BSTR(" didn't output to "));
            err_str(prim_name(cur_prim));
            err_throw();
        }
        if (k == V_REDUCE)
            put(F8, v);
        else if (k == V_MAPSE && is_list(v))
            for (; v != NIL; v = cdr(v))   /* each member, in front */
                put(F8, cons(car(v), get(F8)));
        else
            put(F8, cons(v, get(F8)));
        return NIL;
    }
    default: {   /* HOF_FINISH: the data used up; the output */
        uint8_t k = variant();
        obj acc = get(F8);
        if ((k & 7) == V_REDUCE)
            return acc;
        if ((k & 7) == V_FIND)
            return NIL;   /* none found: the empty list */
        if (k & 8)
            return join(acc);
        return reversed(acc);
    }
    }
}
