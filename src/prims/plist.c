/* plist.c — property lists (Step 5c). Runs from code bank BANK_PRIMS.
 *
 * A word's property list lives in the c field of its binding node
 * (T_BIND, owned by the lower-case canonical word), as a flat list
 * [prop1 value1 prop2 value2 ...]; a word with a non-empty property list
 * is kept by the GC like one with a value or procedure. Names fold case
 * like variable names; property names are compared as EQUALP does.
 * As in UCBLogo, PPROP adds new properties at the front and changes an
 * existing one in place, and PLIST outputs a copy.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank3.text" rodata = ".bank3.rodata"
#endif

#include "core/error.h"
#include "core/heap.h"
#include "core/printer.h"
#include "core/word.h"
#include "prims/prims.h"

/* The binding node for the name in pargs[0] (created if `create`; NIL
   if not and there is none). Numbers name the word they're spelled as. */
static obj plist_bind(bool create)
{
    obj w = pargs[0];
    if (!is_wordlike(w))
        err_bad_input(w);
    if (!is_word(w))
        w = intern(txt_a, obj_text(w, txt_a));
    obj b = create ? word_bind(w) : word_find_bind(w);
    if (create && b == NIL)
        err_bad_input(pargs[0]);   /* a "word or :word can't own one */
    return b;
}

/* the cell holding property `prop` in plist l (its cdr holds the
   value), or NIL; *prev = the value cell before it (NIL if first) */
static obj prop_find(obj l, obj prop, obj *prev)
{
    *prev = NIL;
    for (; l != NIL && cdr(l) != NIL; l = cdr(cdr(l))) {
        if (logo_equal(car(l), prop))
            return l;
        *prev = cdr(l);
    }
    return NIL;
}

obj p_pprop(void)
{
    obj b = plist_bind(true);
    PROTECT(b);   /* a new, empty binding isn't a GC root yet */
    obj prev, cell = prop_find(node_c(b), pargs[1], &prev);
    if (cell != NIL)
        node_set_a(cdr(cell), pargs[2]);
    else
        node_set_c(b, cons(pargs[1], cons(pargs[2], node_c(b))));
    UNPROTECT(1);
    return NOVALUE;
}

obj p_gprop(void)
{
    obj b = plist_bind(false);
    if (b == NIL)
        return NIL;
    obj prev, cell = prop_find(node_c(b), pargs[1], &prev);
    return cell == NIL ? NIL : car(cdr(cell));
}

obj p_remprop(void)
{
    obj b = plist_bind(false);
    if (b == NIL)
        return NOVALUE;
    obj prev, cell = prop_find(node_c(b), pargs[1], &prev);
    if (cell != NIL) {
        obj rest = cdr(cdr(cell));
        if (prev == NIL)
            node_set_c(b, rest);
        else
            node_set_b(prev, rest);
    }
    return NOVALUE;
}

static obj plist_of(void)
{
    obj b = plist_bind(false);
    return b == NIL ? NIL : node_c(b);
}

/* a copy, so later PPROP / REMPROP don't change it (as UCBLogo) */
obj p_plist(void)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (obj l = plist_of(); l != NIL; l = cdr(l))
        lb_add(&lb, car(l));
    UNPROTECT(1);
    return lb.head;
}

obj p_plistp(void) { return truth_obj(plist_of() != NIL); }

/* PLISTS: a contents list [[] [] [names with property lists]] */
obj p_plists(void)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (uint8_t i = 0; i < OBHASH; ++i)
        for (obj c = word_bucket(i); c != NIL; c = cdr(c)) {
            obj w = car(c);
            if ((node_extra(w) & (WF_CANON | WF_QUOTE | WF_COLON)) != WF_CANON)
                continue;   /* bindings belong to canonical words */
            obj b = node_c(w);
            if (b != NIL && node_c(b) != NIL)
                lb_add(&lb, w);
        }
    obj r = cons(lb.head, NIL);
    r = cons(NIL, r);
    r = cons(NIL, r);
    UNPROTECT(1);
    return r;
}
