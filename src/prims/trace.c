/*
 * trace.c — TRACE UNTRACE STEP UNSTEP TRACEDP STEPPEDP: the flags on
 * names that core/debug.c's reports look at (TRACED and STEPPED are
 * library procedures). Each takes a name, a list of names, or a contents
 * list [procs names plists]; the flag is the name's, so it covers a
 * procedure, variable and property list of that name together.
 * Code bank 13 (BANK_GRAPHICS2: room).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank13.text" rodata = ".bank13.rodata"
#endif

#include "core/error.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/word.h"
#include "prims/prims.h"

static void set_flag(obj w, uint8_t flag, bool on)
{
    if (!is_word(w))
        err_bad_input(w);
    obj c = word_canon(w);
    uint8_t f = node_extra(c);
    node_set_extra(c, (uint8_t)(on ? f | flag : f & ~flag));
}

/* a name, or a list of names or of lists of names (a contents list) */
static void walk(obj x, uint8_t flag, bool on)
{
    if (!is_list(x)) {
        set_flag(x, flag, on);
        return;
    }
    for (; x != NIL; x = cdr(x))
        walk(car(x), flag, on);
}

static obj set_flags(uint8_t flag, bool on)
{
    walk(pargs[0], flag, on);
    if (on)
        dbg_on = 1;   /* the evaluator calls debug.c's hooks from now on */
    return NOVALUE;
}

obj p_trace(void) { return set_flags(WF_TRACED, true); }
obj p_untrace(void) { return set_flags(WF_TRACED, false); }
obj p_step(void) { return set_flags(WF_STEPPED, true); }
obj p_unstep(void) { return set_flags(WF_STEPPED, false); }

/* the first name in a contents list (UCBLogo: only it is tested) */
static obj flag_test(uint8_t flag)
{
    obj x = pargs[0];
    while (is_list(x)) {
        while (x != NIL && car(x) == NIL)   /* [[] [v]]: skip empty parts */
            x = cdr(x);
        if (x == NIL)
            err_bad_input(pargs[0]);
        x = car(x);
    }
    if (!is_word(x))
        err_bad_input(pargs[0]);
    return truth_obj((node_extra(word_canon(x)) & flag) != 0);
}

obj p_tracedp(void) { return flag_test(WF_TRACED); }
obj p_steppedp(void) { return flag_test(WF_STEPPED); }
