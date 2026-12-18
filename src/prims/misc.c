/* misc.c — output, variables, and workspace primitives.
   Runs from code bank BANK_PRIMS. */
#if defined(HAL_X16)
#pragma clang section text = ".bank3.text" rodata = ".bank3.rodata"
#endif

#include "core/error.h"
#include "core/bank.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/parse.h"
#include "core/printer.h"
#include "core/repl.h"
#include "core/stack.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"

/* ---- output ---------------------------------------------------------- */

static obj output(bool brackets, bool spaces, bool newline)
{
    for (uint8_t i = 0; i < pargc; ++i) {
        if (i && spaces)
            con_putc(' ');
        print_obj(pargs[i], brackets, con_putc);
    }
    if (newline)
        con_putc('\n');
    return NOVALUE;
}

obj p_print(void) { return output(false, true, true); }
obj p_show(void) { return output(true, true, true); }
obj p_type(void) { return output(false, false, false); }

/* .IMPLIEDSHOW tf: at the prompt, show a value the line leaves over
   (each one, as a Haskell prompt does) instead of the error. The
   evaluator calls dont_say for every value left over. */
static bool implied;

obj p_impliedshow(void)
{
    /* not arg_truth (table.c): a second caller would keep it out of
       line in resident RAM */
    obj c = is_word(pargs[0]) ? word_canon(pargs[0]) : NIL;
    if (c != w_true && c != w_false)
        err_bad_input(pargs[0]);
    implied = c == w_true;
    return NOVALUE;
}

BANKED_ENTRY void dont_say_impl(obj v)
{
    /* sp == 2: the evaluator is at the line typed at the prompt
       (eval_line's [K_DONE][rest] at 0 and 1, its K_SEQ_STMT taken
       off), or at a PAUSE's prompt the same above its frame; a
       procedure, RUN or loop would have frames above */
    if (sp != (pause_at ? pause_at + 3 : 2) || !implied) {
        ++sp;   /* the K_SEQ_STMT back on, so the error shows the line */
        err_dont_say(v);
    }
    print_obj(v, true, con_putc);
    con_putc('\n');
}

/* ---- variables ------------------------------------------------------- */

static obj var_bind(uint8_t i)
{
    obj b = word_bind(pargs[i]);
    if (b == NIL)
        err_bad_input(pargs[i]);
    return b;
}

obj p_make(void)
{
    node_set_a(var_bind(0), pargs[1]);
    if (dbg_on)
        dbg_hook(DBG_ASSIGN, mkfix(2));   /* TRACE: "Make "v 2" */
    return NOVALUE;
}

/* LOCALMAKE name value: LOCAL then MAKE, in the caller's procedure (UCBLogo
   has it as a library macro; a primitive runs in the caller's frame) */
obj p_localmake(void)
{
    eval_local(pargs[0]);
    return p_make();
}

/* NAME value name: MAKE with its inputs the other way round */
obj p_name(void)
{
    obj v = pargs[0];
    pargs[0] = pargs[1];
    pargs[1] = v;
    return p_make();
}

obj p_ignore(void) { return NOVALUE; }

obj p_thing(void)
{
    obj b = word_find_bind(pargs[0]);
    if (!is_word(pargs[0]))
        err_bad_input(pargs[0]);
    if (b == NIL || node_a(b) == UNBOUND)
        err_no_value(pargs[0]);
    return node_a(b);
}

obj p_local(void)
{
    for (uint8_t i = 0; i < pargc; ++i) {
        obj x = pargs[i];
        if (is_list(x))
            for (; x != NIL; x = cdr(x))
                eval_local(car(x));
        else
            eval_local(x);
    }
    return NOVALUE;
}

/* "{unknown" name: a call of a name that had no procedure when the line
   was parsed (parse.c) has been reached */
obj p_unknown(void) { err_dont_know(pargs[0]); }

obj p_namep(void)
{
    if (is_list(pargs[0]) || is_array(pargs[0]))   /* UCBLogo */
        err_bad_input(pargs[0]);
    obj b = word_find_bind(pargs[0]);
    return truth_obj(b != NIL && node_a(b) != UNBOUND);
}

obj p_repcount(void) { return eval_repcount(); }

/* ---- system ---------------------------------------------------------- */

obj p_bye(void)
{
    repl_quit();
    return NOVALUE;
}

obj p_recycle(void)
{
    gc_collect();
    return NOVALUE;
}

obj p_nodes(void) { return num_from_i32(heap_free()); }

/* MORE: page the screen's output until the next prompt (hal.h
   con_more_start), on the text screen (split screen's 5 rows make poor
   pages; a turtle command brings it back): MORE PRINT PRIMITIVES. Ours,
   like DOS's MORE. */
obj p_more(void)
{
    if (screen_get() != SCREEN_TEXT)
        screen_set(SCREEN_TEXT);
    con_more_start();
    return NOVALUE;
}

/* GC, (GC anything): collect garbage now (UCBLogo's input asks for a
   full collection; ours always is one) */
obj p_gc(void)
{
    gc_collect();
    return NOVALUE;
}

/* ARITY name: [min default max] inputs of a procedure, max -1 if
   unlimited (UCBLogo) */
obj p_arity(void)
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
