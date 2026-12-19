/* procinfo.c — FULLTEXT and ARITY: what a procedure is. Code bank 20
   (BANK_EXTRA), through far.c's p_fulltext and p_arity; ARITY was in
   bank 3, moved to make room there. */
#if defined(HAL_X16)
#pragma clang section text = ".bank20.text" rodata = ".bank20.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/parse.h"
#include "core/word.h"
#include "prims/prims.h"

/* FULLTEXT (UCBLogo): a procedure as it was typed, one word per line
   with its spaces and comments, then "end"; a procedure with no text
   (DEFINE, COPYDEF) as TEXT's lines under a [to ...] title. */

/* a source line (a T_STR chain) as a word, up to WORD_MAX characters */
static obj line_word(obj s)
{
    uint8_t n = 0;
    for (; s != NIL; s = node_c(s)) {
        uint8_t k = node_extra(s);
        for (uint8_t j = 0; j < k && n < WORD_MAX; ++j)
            txt_a[n++] = (char)node_byte(s, (uint8_t)(2 + j));
    }
    return intern(txt_a, n);
}

/* :name, for a rebuilt title */
static obj colon(obj w)
{
    txt_a[0] = ':';
    return intern(txt_a, (uint8_t)(1 + word_text(w, txt_a + 1)));
}

BANKED_ENTRY obj fulltext_impl(void)
{
    /* TEXT first: its errors for a primitive or an unknown name, and
       the inputs and lines for a procedure with no text (the table entry
       on the C stack: resident, as prim_call needs) */
    struct prim m = {p_text, 1, CTL_NONE, BANK_WORKSPACE};
    obj t = prim_call(&m);
    PROTECT(t);
    obj src = proc_source(word_proc(pargs[0]));
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    if (src != NIL && car(src) != NIL) {
        lb_add(&lb, line_word(car(src)));
    } else {   /* [to name :a [:b 5] 2] */
        lbuild tl;
        lb_init(&tl);
        PROTECT(tl.head);
        obj p = word_proc(pargs[0]);
        lb_add(&tl, p != NIL && !IS_FIX(p) && is_macro_flags(node_extra(p)) ? w_macro : w_to);
        lb_add(&tl, pargs[0]);
        for (obj f = car(t); f != NIL; f = cdr(f)) {
            obj x = car(f);
            lb_add(&tl, is_word(x) ? colon(x) : is_cons(x) ? cons(colon(car(x)), cdr(x)) : x);
        }
        lb_add(&lb, tl.head);
        UNPROTECT(1);
    }
    if (src != NIL) {
        for (obj l = cdr(src); l != NIL; l = cdr(l))
            lb_add(&lb, line_word(car(l)));
        lb_add(&lb, w_end);
    } else {
        for (obj l = cdr(t); l != NIL; l = cdr(l))
            lb_add(&lb, car(l));
        lb_add(&lb, cons(w_end, NIL));
    }
    UNPROTECT(2);
    return lb.head;
}

/* ARITY name: [min default max] inputs of a procedure, max -1 if
   unlimited (UCBLogo) */
BANKED_ENTRY obj arity_impl(void)
{
    obj w = pargs[0];
    if (!is_word(w) || num_is_number_obj(w))
        err_bad_input(w);
    obj p = word_proc(w);
    if (p == NIL)
        err_dont_know(w);
    uint8_t d, lo, hi;
    procref_arity(p, &d, &lo, &hi);
    return cons(mkfix(lo), cons(mkfix(d), cons(mkfix(hi == REST ? -1 : hi), NIL)));
}
