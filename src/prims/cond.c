/*
 * cond.c — IF IFELSE AND OR NOT TEST when a condition is a list: as in
 * UCBLogo, the list is run as an expression and its value used, and AND
 * and OR stop at the first input that decides, so
 *   and [:x > 0] [1 / :x > 2]
 * never divides by 0. Code bank BANK_SORT (18), through cond_start and
 * cond_step (far.c).
 *
 * AND OR NOT TEST share IF's control code (prims.def CTRLK; the bank
 * byte tells them apart), so the evaluator sends all of them here, and
 * IF and IFELSE when their condition is a list. With no list among the
 * inputs the answer is worked out at once, with no frame. A list needs
 * a loop frame (loops.c's layout, so the frame chain, THROW and errors
 * treat it as any loop): f1 the input being run, f4 it as given, f7 the
 * inputs (the others' values meanwhile), as a list. The list's value
 * comes back in PH_LOGIC and takes the list's place; IF and IFELSE are
 * then called again with the condition a word, and what they give back
 * (PH_LOGIC_IF) is our value.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank18.text" rodata = ".bank18.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

/* loops.c's frame fields */
#define FRAME LOOP_FRAME
#define FIELD(i) ((uint16_t)(sp - 1 - (i)))
#define PHASE 0
#define PRIM  1
#define F1    2
#define F4    5
#define F7    9
#define XPREV 11

enum { LG_IF, LG_AND, LG_OR, LG_NOT, LG_TEST };   /* the bank byte */

static obj get(uint8_t i) { return stack_field(i); }
static void put(uint8_t i, obj v) { sset(FIELD(i), v); }

static void push_frame(void)
{
    spush(stack_enc(xp));
    for (uint8_t i = 1; i < FRAME; ++i)
        spush(NIL);
    put(PRIM, mkfix(cur_prim));
    xp = sp - 1;   /* on the chain before anything can go wrong */
}

static void drop_frame(void)
{
    xp = stack_dec(get(XPREV));
    sp -= FRAME;
}

/* The conditions in pargs from input i on; framed: the frame is there */
static uint8_t logic(uint8_t i, bool framed)
{
    uint8_t kind = prims[cur_prim].bank;
    uint8_t n = kind == LG_IF ? 1 : pargc;   /* IF: just the condition */
    bool r = kind != LG_OR;
    for (; i < n; ++i) {
        obj x = pargs[i];
        if (is_list(x)) {   /* run it; its value comes back to cond_step */
            if (!framed)
                push_frame();
            obj l = NIL;
            PROTECT(l);
            for (uint8_t k = pargc; k-- > 0;)
                l = cons(pargs[k], l);
            UNPROTECT(1);
            put(F7, l);
            put(F4, x);
            put(F1, mkfix(i));
            put(PHASE, mkfix(PH_LOGIC));
            loop_arg = eval_list_trees(x);
            return LA_EXPR;
        }
        obj c = is_word(x) ? word_canon(x) : NIL;
        if (c != w_true && c != w_false)
            err_bad_input(x);
        r = c == w_true;
        if (kind == LG_AND ? !r : kind == LG_OR && r)
            break;
    }
    if (kind == LG_IF) {   /* IF again, its condition now a word */
        if (!framed)
            push_frame();
        pargs[0] = truth_obj(r);
        put(PHASE, mkfix(PH_LOGIC_IF));
        loop_arg = mkfix(cur_prim);
        return LA_CALL;
    }
    if (framed)
        drop_frame();
    loop_arg = NOVALUE;
    if (kind == LG_TEST) {   /* the result, local to the procedure */
        obj w = intern_cstr(BSTR(" test"));
        eval_local(w);
        node_set_a(word_bind(w), truth_obj(r));
    } else {
        loop_arg = truth_obj(kind == LG_NOT ? !r : r);
    }
    return LA_DONE;
}

BANKED_ENTRY uint8_t cond_start_impl(void) { return logic(0, false); }

/* the frame is at the top (K_LOOP popped); v: what was run gave */
BANKED_ENTRY uint8_t cond_step_impl(obj v)
{
    if (fixval(get(PHASE)) == PH_LOGIC_IF) {   /* IF's value is ours */
        drop_frame();
        loop_arg = v;
        return LA_DONE;
    }
    if (v == NOVALUE)   /* the list gave nothing: UCBLogo's words */
        err_bad_input(intern_cstr(BSTR("nothing")));
    uint8_t i = (uint8_t)fixval(get(F1)), k = 0;
    for (obj l = get(F7); l != NIL; l = cdr(l))
        pargs[k++] = car(l);
    pargc = k;
    pargs[i] = v;
    return logic(i, true);
}
