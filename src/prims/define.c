/*
 * define.c — DEFINE and COPYDEF: procedures from data (TEXT's form) or
 * copied under a new name. Code bank BANK_DATA2 (6), moved out of the
 * workspace bank (12, listing.c) when it filled up; the "is a
 * primitive" check is reached through its resident wrapper (far.c
 * check_redefine).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank6.text" rodata = ".bank6.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/parse.h"
#include "core/word.h"
#include "prims/prims.h"

/* a word's colon form: b -> :b */
static obj colon_word(obj w)
{
    uint8_t n = word_text(w, txt_b);
    if (n >= WORD_MAX)
        err_bad_input(w);   /* no room for the colon */
    txt_a[0] = ':';
    for (uint8_t i = 0; i < n; ++i)
        txt_a[i + 1] = txt_b[i];
    return intern(txt_a, (uint8_t)(n + 1));
}

/* TEXT's inputs back to TO's form ([b 5] -> [:b 5]); bad ones are left
   for proc_define to report */
static obj to_formals(obj fl)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (; fl != NIL; fl = cdr(fl)) {
        obj f = car(fl);
        if (is_word(f) && !IS_FIX(f) && !num_is_number_obj(f)) {
            lb_add(&lb, colon_word(f));
        } else if (is_cons(f) && is_word(car(f))) {
            obj c = colon_word(car(f));
            lb_add(&lb, cons(c, cdr(f)));
        } else {
            lb_add(&lb, f);
        }
    }
    UNPROTECT(1);
    return lb.head;
}

static obj define(uint8_t pf)
{
    obj name = pargs[0], text = pargs[1];
    if (!is_word(name))
        err_bad_input(name);
    if (!is_cons(text) || !is_list(car(text)))
        err_bad_input(text);
    for (obj l = cdr(text); l != NIL; l = cdr(l))
        if (!is_cons(l) || !is_list(car(l)))
            err_bad_input(text);
    check_redefine(name, word_find_bind(name));
    proc_define(name, to_formals(car(text)), cdr(text), pf);
    return NOVALUE;
}

obj p_define(void) { return define(0); }

/* .DEFMACRO name text: DEFINE, the procedure a macro */
obj p_defmacro(void) { return define(PF_MACRO); }

/* MACROP name, MACRO? name */
obj p_macrop(void)
{
    obj w = pargs[0];
    if (!is_word(w))
        err_bad_input(w);
    obj p = num_is_number_obj(w) ? NIL : word_proc(w);
    return truth_obj(p != NIL && !IS_FIX(p) && is_macro_flags(node_extra(p)));
}

/* COPYDEF new old: new gets old's definition (a primitive too). The copy
   is a new procedure so its title shows the new name. */
obj p_copydef(void)
{
    obj new = pargs[0], old = pargs[1];
    if (!is_word(new))
        err_bad_input(new);
    if (!is_word(old))
        err_bad_input(old);
    obj p = word_proc(old);
    if (p == NIL)
        err_dont_know(old);
    obj b = word_bind(new);
    check_redefine(new, b);
    PROTECT(b);
    if (is_tag(p, T_PROC)) {
        obj src = proc_source(p);
        obj body = src == NIL ? NIL : cons(NIL, cdr(src));   /* title rebuilt */
        PROTECT(body);
        obj lines = cons(proc_lines(p), body);
        PROTECT(lines);
        obj fb = cons(proc_formals(p), lines);
        PROTECT(fb);
        obj q = node_new(T_PROC, new, fb, NIL);
        node_set_extra(q, node_extra(p));
        p = q;
        UNPROTECT(3);
    }
    node_set_b(b, p);
    defgen = (uint16_t)((defgen + 1) & 0x3FFF);   /* calls compiled to the old */
    UNPROTECT(1);
    return NOVALUE;
}

