/* logic.c — comparison, type predicates, AND / OR / NOT.
   Runs from code bank BANK_PRIMS. */
#if defined(HAL_X16)
#pragma clang section text = ".bank3.text" rodata = ".bank3.rodata"
#endif

#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

static inline char lower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }

/* EQUALP for two non-lists */
static bool atom_equal(obj a, obj b)
{
    if (a == b)
        return true;
    if (!is_wordlike(a) || !is_wordlike(b))
        return false;   /* arrays (and anything else) only by identity */
    num x, y;
    if (num_of(a, &x) && num_of(b, &y))
        return num_cmp(&x, &y) == 0;
    if (is_word(a) && is_word(b))
        return word_canon(a) == word_canon(b);
    /* a number and a non-numeric word */
    uint8_t n = obj_text(a, txt_a);
    if (obj_text(b, txt_b) != n)
        return false;
    for (uint8_t i = 0; i < n; ++i)
        if (lower(txt_a[i]) != lower(txt_b[i]))
            return false;
    return true;
}

/* EQUALP. Not recursive: C recursion on the 6502 is limited by the
   256-byte hardware stack (40 nested lists crashed it). Compare the
   first members now and keep the pair of rests on the evaluator's stack
   (banked RAM, above its top) for later, so nesting depth is limited
   only by that stack (a "Stack overflow" error, not a crash). */
static bool obj_equal(obj a, obj b)
{
    uint16_t base = sp;
    for (;;) {
        if (a != b) {
            if (is_list(a) || is_list(b)) {
                if (!is_cons(a) || !is_cons(b))
                    goto differ;   /* a list and a non-list, or [] and [x] */
                spush(cdr(a));
                spush(cdr(b));
                a = car(a);
                b = car(b);
                continue;
            }
            if (!atom_equal(a, b))
                goto differ;
        }
        if (sp == base)
            return true;
        b = spop();
        a = spop();
    }
differ:
    sp = base;
    return false;
}

bool logo_equal(obj a, obj b) { return obj_equal(a, b); }

obj p_equalp(void) { return truth_obj(obj_equal(pargs[0], pargs[1])); }
obj p_notequalp(void) { return truth_obj(!obj_equal(pargs[0], pargs[1])); }

/* LESSP and friends: compare the two inputs as numbers, -1 / 0 / 1;
   non-numbers are an error */
static int8_t compare_args(void)
{
    num a, b;
    if (!num_of(pargs[0], &a))
        err_bad_input(pargs[0]);
    if (!num_of(pargs[1], &b))
        err_bad_input(pargs[1]);
    return num_cmp(&a, &b);
}

obj p_lessp(void) { return truth_obj(compare_args() < 0); }
obj p_greaterp(void) { return truth_obj(compare_args() > 0); }
obj p_lessequalp(void) { return truth_obj(compare_args() <= 0); }
obj p_greaterequalp(void) { return truth_obj(compare_args() >= 0); }

/* NUMBERP: a number, or a word that reads as one ("3.5 is) */
obj p_numberp(void)
{
    num n;
    return truth_obj(!is_list(pargs[0]) && num_of(pargs[0], &n));
}

obj p_wordp(void) { return truth_obj(is_word(pargs[0]) || num_is_number_obj(pargs[0])); }
obj p_listp(void) { return truth_obj(is_list(pargs[0])); }

/* EMPTYP: the empty list or the empty word */
obj p_emptyp(void)
{
    obj x = pargs[0];
    if (x == NIL)
        return w_true;
    if (is_word(x))
        return truth_obj(word_text(x, txt_a) == 0);
    return w_false;
}

/* AND: TRUE if all its inputs (TRUE or FALSE, any number) are TRUE;
   all are evaluated first, as in UCBLogo with word inputs */
obj p_and(void)
{
    bool r = true;
    for (uint8_t i = 0; i < pargc; ++i)
        r = arg_truth(i) && r;
    return truth_obj(r);
}

/* OR: TRUE if any input is TRUE (all evaluated first) */
obj p_or(void)
{
    bool r = false;
    for (uint8_t i = 0; i < pargc; ++i)
        r = arg_truth(i) || r;
    return truth_obj(r);
}

obj p_not(void) { return truth_obj(!arg_truth(0)); }
