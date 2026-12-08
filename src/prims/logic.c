/* logic.c — comparison, type predicates, AND / OR / NOT.
   Runs from code bank BANK_PRIMS. */
#if defined(HAL_X16)
#pragma clang section text = ".bank3.text" rodata = ".bank3.rodata"
#endif

#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/word.h"
#include "prims/prims.h"

static inline char lower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }

static bool obj_equal(obj a, obj b, uint8_t depth)
{
    if (a == b)
        return true;
    bool la = is_list(a), lb = is_list(b);
    if (la || lb) {
        if (!la || !lb || depth > 40)
            return false;
        while (a != NIL && b != NIL) {
            if (!obj_equal(car(a), car(b), (uint8_t)(depth + 1)))
                return false;
            a = cdr(a);
            b = cdr(b);
        }
        return a == b;
    }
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

bool logo_equal(obj a, obj b) { return obj_equal(a, b, 0); }

obj p_equalp(void) { return truth_obj(obj_equal(pargs[0], pargs[1], 0)); }
obj p_notequalp(void) { return truth_obj(!obj_equal(pargs[0], pargs[1], 0)); }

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

obj p_numberp(void)
{
    num n;
    return truth_obj(!is_list(pargs[0]) && num_of(pargs[0], &n));
}

obj p_wordp(void) { return truth_obj(is_word(pargs[0]) || num_is_number_obj(pargs[0])); }
obj p_listp(void) { return truth_obj(is_list(pargs[0])); }

obj p_emptyp(void)
{
    obj x = pargs[0];
    if (x == NIL)
        return w_true;
    if (is_word(x))
        return truth_obj(word_text(x, txt_a) == 0);
    return w_false;
}

obj p_and(void)
{
    bool r = true;
    for (uint8_t i = 0; i < pargc; ++i)
        r = arg_truth(i) && r;
    return truth_obj(r);
}

obj p_or(void)
{
    bool r = false;
    for (uint8_t i = 0; i < pargc; ++i)
        r = arg_truth(i) || r;
    return truth_obj(r);
}

obj p_not(void) { return truth_obj(!arg_truth(0)); }
