/* data.c — word and list primitives. Runs from code bank BANK_PRIMS. */
#if defined(HAL_X16)
#pragma clang section text = ".bank3.text" rodata = ".bank3.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/word.h"
#include "prims/prims.h"

#if !defined(HAL_X16)
/* the bank-3 primitives' shared text buffers (prims.h) */
char txt_a[256], txt_b[256];   /* X16: golden RAM, see prims.h */
#endif

/* a copy of the list l without its last member (BUTLAST) */
static obj copy_list_but_last(obj l)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (; cdr(l) != NIL; l = cdr(l))
        lb_add(&lb, car(l));
    UNPROTECT(1);
    return lb.head;
}

/* FIRST / BUTFIRST of one value (also used by FIRSTS / BUTFIRSTS) */
obj first_of(obj x)
{
    if (is_cons(x))
        return car(x);
    if (is_array(x))
        return node_b(x);   /* FIRST of an array is its origin (UCBLogo) */
    if (!is_wordlike(x) || obj_text(x, txt_a) == 0)
        err_bad_input(x);
    return word_from_text(txt_a, 1);
}

/* BUTFIRST of one value: a list's rest (shared, not copied), a word
   without its first character */
obj butfirst_of(obj x)
{
    if (is_cons(x))
        return cdr(x);
    uint8_t n;
    if (!is_wordlike(x) || (n = obj_text(x, txt_a)) == 0)
        err_bad_input(x);
    return word_from_text(txt_a + 1, (uint8_t)(n - 1));
}

obj p_first(void) { return first_of(pargs[0]); }
obj p_butfirst(void) { return butfirst_of(pargs[0]); }

/* LAST: a list's last member, a word's last character */
obj p_last(void)
{
    obj x = pargs[0];
    if (is_cons(x)) {
        while (cdr(x) != NIL)
            x = cdr(x);
        return car(x);
    }
    if (x == NIL)
        err_bad_input(x);
    uint8_t n = arg_text(0, txt_a);
    if (n == 0)
        err_bad_input(x);
    return word_from_text(txt_a + n - 1, 1);
}

/* BUTLAST: a list without its last member (a copy), a word without its
   last character */
obj p_butlast(void)
{
    obj x = pargs[0];
    if (is_cons(x))
        return copy_list_but_last(x);
    if (x == NIL)
        err_bad_input(x);
    uint8_t n = arg_text(0, txt_a);
    if (n == 0)
        err_bad_input(x);
    return word_from_text(txt_a, (uint8_t)(n - 1));
}

/* FPUT x l: x in front of the list l (one new cell; l is shared) */
/* FPUT or LPUT onto a word (UCBLogo): the thing must be a one-character
   word, else the error names the word; NIL if the second input isn't a
   word (a word is never NIL) */
static obj onto_word(bool at_end)
{
    obj w = pargs[1], x = pargs[0];
    if (is_list(w) || is_array(w))
        return NIL;
    if (is_list(x) || is_array(x) || obj_text(x, txt_b) != 1)
        err_bad_input(w);
    if (at_end) {
        pargs[0] = w;
        pargs[1] = x;
    }
    return p_word();
}

obj p_fput(void)
{
    obj w = onto_word(false);
    if (w != NIL)
        return w;
    arg_list(1);
    return cons(pargs[0], pargs[1]);
}

/* LPUT x l: a copy of l with x at the end */
obj p_lput(void)
{
    obj w = onto_word(true);
    if (w != NIL)
        return w;
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (obj l = arg_list(1); l != NIL; l = cdr(l))
        lb_add(&lb, car(l));
    lb_add(&lb, pargs[0]);
    UNPROTECT(1);
    return lb.head;
}

/* LIST: its inputs as a list (any number, two by default) */
obj p_list(void)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (uint8_t i = 0; i < pargc; ++i)
        lb_add(&lb, pargs[i]);
    UNPROTECT(1);
    return lb.head;
}

/* SENTENCE (SE): its inputs joined as one list; list inputs give their
   members, word inputs themselves */
obj p_sentence(void)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (uint8_t i = 0; i < pargc; ++i) {
        obj x = pargs[i];
        if (is_list(x))
            for (; x != NIL; x = cdr(x))
                lb_add(&lb, car(x));
        else if (is_array(x))   /* words and lists only (UCBLogo) */
            err_bad_input(x);
        else
            lb_add(&lb, x);
    }
    UNPROTECT(1);
    return lb.head;
}

/* WORD: its inputs (words) joined as one word */
obj p_word(void)
{
    char *part = txt_b;
    uint16_t len = 0;
    for (uint8_t i = 0; i < pargc; ++i) {
        uint8_t n = arg_text(i, part);
        if (len + n > WORD_MAX)
            err_simple(7, BSTR("Word too long"));
        for (uint8_t k = 0; k < n; ++k)
            txt_a[len++] = part[k];
    }
    return word_from_text(txt_a, (uint8_t)len);
}

/* COUNT: members of a list or array, characters of a word */
obj p_count(void)
{
    obj x = pargs[0];
    if (is_list(x))
        return num_from_i32(list_length(x));
    if (is_array(x))
        return num_from_i32(array_len(x));
    return num_from_i32(arg_text(0, txt_a));
}
