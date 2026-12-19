/* redef.c — may a program redefine a primitive? (TO, DEFINE, COPYDEF,
   ERASE: prims/listing.c). Code bank 20 (BANK_EXTRA), through far.c's
   fixed_primitive: bank 12 had no room for REDEFP. */
#if defined(HAL_X16)
#pragma clang section text = ".bank20.text" rodata = ".bank20.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/evalint.h"
#include "core/heap.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

/* Primitives here that are library procedures in UCBLogo (or not in it
   at all): a program may define its own, as it could in UCBLogo (many
   from the books define QUOTED, REVERSE, ABS, ...). */
static const char redefinable_names[] =
    " abs do.until do.while for foreach gensym ignore invoke localmake mdarray"
    " mditem mdsetitem name quoted recycle reverse until while xcor ycor ";

static bool redefinable(const char *name)
{
    for (const char *p = redefinable_names; *p; ++p) {
        if (*p != ' ')
            continue;
        const char *a = p + 1, *b = name;
        while (*b && *a == *b)
            ++a, ++b;
        if (!*b && *a == ' ')
            return true;
    }
    return false;
}

/* bind (name's binding) holds a primitive a program may not replace? */
BANKED_ENTRY bool fixed_primitive_impl(obj bind)
{
    obj p = bind == NIL ? NIL : node_b(bind);
    if (!IS_FIX(p) || redefinable(prim_name((uint16_t)fixval(p))))
        return false;
    /* REDEFP "TRUE (UCBLogo): any primitive may be redefined */
    obj r = word_find_bind(intern_cstr(BSTR("redefp")));
    return r == NIL || !is_word(node_a(r)) || word_canon(node_a(r)) != w_true;
}

/* A macro returned v (eval.c K_MACRO), which RUNs it next: "Macro
   returned x instead of a list" (29) unless it's a list. Finished RUN
   lists below ([NIL][K_SEQ_RUN], the call ended one) go, as they only
   pass the value on: so a macro that repeats by calling itself last
   (its expansion's last instruction) runs in constant space, as in
   UCBLogo. A finished statement list stays, for its check that no value
   is left over and for the line an error shows. */
BANKED_ENTRY void macro_check_impl(obj v)
{
    if (v != NOVALUE && is_list(v)) {
        while (sp >= 2 && sget(sp - 2) == NIL && sget(sp - 1) == K_SEQ_RUN)
            sp -= 2;
        return;
    }
    err_begin();
    err_code = 29;
    err_str(BSTR("Macro returned "));
    if (v == NOVALUE)
        err_str(BSTR("nothing"));
    else
        err_obj(v);
    err_str(BSTR(" instead of a list"));
    err_throw();
}

/* GOTO tag: find TAG "tag among the instructions of the running
   procedure's body (its parsed form: a TAG inside a list isn't one, as
   in UCBLogo) and output those after it */
static bool same_tag(obj a, obj b)
{
    if (is_word(a) && is_word(b))
        return word_canon(a) == word_canon(b);
    return a == b;
}

BANKED_ENTRY void goto_jump_impl(void)
{
    obj tag = pargs[0];
    obj p = sget(eval_fp - F_PROC);
    obj c = node_c(p);   /* (gen . (binds . trees)), as user_call left it */
    if (c != NIL && !(node_extra(p) & PF_RUN))
        for (obj t = cdr(cdr(c)); t != NIL; t = cdr(t)) {
            obj x = car(t);
            if (!is_tag(x, T_TCALL) || (node_extra(x) & TC_NARGS) != 1 ||
                !IS_FIX(node_a(x)) || prims[fixval(node_a(x))].fn != p_tag)
                continue;
            obj a = node_b(x);   /* "word, or a number as itself */
            if (is_tag(a, T_TCONST))
                a = node_a(a);
            if (same_tag(a, tag)) {
                /* as a tail call clears the frame (eval.c user_call):
                   loops and CATCH undone, REPEAT's register back */
                PROTECT(t);
                unwind_to(eval_fp);
                sp = eval_fp + 1;
                eval_rp = stack_dec(sget(eval_fp - F_PREV_RP));
                spush(t);   /* from the TAG, which does nothing */
                spush(K_SEQ_STMT);
                UNPROTECT(1);
                return;
            }
        }
    err_bad_input(tag);
}
