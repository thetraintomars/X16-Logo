/* data.c — word and list primitives. Runs from code bank BANK_PRIMS. */
#if defined(HAL_X16)
#pragma clang section text = ".bank3.text" rodata = ".bank3.rodata"
#endif

#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/word.h"
#include "prims/prims.h"

static char tb[WORD_MAX + 1];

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

obj p_first(void)
{
    obj x = pargs[0];
    if (is_cons(x))
        return car(x);
    if (x == NIL)
        err_bad_input(x);
    uint8_t n = arg_text(0, tb);
    if (n == 0)
        err_bad_input(x);
    return word_from_text(tb, 1);
}

obj p_butfirst(void)
{
    obj x = pargs[0];
    if (is_cons(x))
        return cdr(x);
    if (x == NIL)
        err_bad_input(x);
    uint8_t n = arg_text(0, tb);
    if (n == 0)
        err_bad_input(x);
    return word_from_text(tb + 1, (uint8_t)(n - 1));
}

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
    uint8_t n = arg_text(0, tb);
    if (n == 0)
        err_bad_input(x);
    return word_from_text(tb + n - 1, 1);
}

obj p_butlast(void)
{
    obj x = pargs[0];
    if (is_cons(x))
        return copy_list_but_last(x);
    if (x == NIL)
        err_bad_input(x);
    uint8_t n = arg_text(0, tb);
    if (n == 0)
        err_bad_input(x);
    return word_from_text(tb, (uint8_t)(n - 1));
}

obj p_fput(void)
{
    arg_list(1);
    return cons(pargs[0], pargs[1]);
}

obj p_lput(void)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (obj l = arg_list(1); l != NIL; l = cdr(l))
        lb_add(&lb, car(l));
    lb_add(&lb, pargs[0]);
    UNPROTECT(1);
    return lb.head;
}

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
        else
            lb_add(&lb, x);
    }
    UNPROTECT(1);
    return lb.head;
}

obj p_word(void)
{
    static char part[WORD_MAX + 1];
    uint16_t len = 0;
    for (uint8_t i = 0; i < pargc; ++i) {
        uint8_t n = arg_text(i, part);
        if (len + n > WORD_MAX)
            err_simple("Word too long");
        for (uint8_t k = 0; k < n; ++k)
            tb[len++] = part[k];
    }
    return word_from_text(tb, (uint8_t)len);
}

obj p_count(void)
{
    obj x = pargs[0];
    if (is_list(x))
        return num_from_i32(list_length(x));
    return num_from_i32(arg_text(0, tb));
}

obj p_item(void)
{
    int32_t i = arg_int(0);
    obj x = pargs[1];
    if (i < 1)
        err_bad_input(pargs[0]);
    if (is_list(x)) {
        for (; x != NIL && i > 1; --i)
            x = cdr(x);
        if (x == NIL)
            err_bad_input(pargs[0]);
        return car(x);
    }
    uint8_t n = arg_text(1, tb);
    if (i > n)
        err_bad_input(pargs[0]);
    return word_from_text(tb + i - 1, 1);
}
