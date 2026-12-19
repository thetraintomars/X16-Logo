/*
 * flow.c — what a macro's output and GOTO need of the evaluator's stack:
 * macro_check (eval.c K_MACRO) and goto_jump (GOTO). Code bank
 * BANK_DATA2 (6), through resident wrappers (far.c); moved from bank 20
 * when SETSCRUNCH needed its room.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank6.text" rodata = ".bank6.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/eval.h"
#include "core/evalint.h"
#include "core/heap.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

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
