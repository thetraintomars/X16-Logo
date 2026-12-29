/* errmsg.c — the error messages built from Logo values: "x has no
   value", "I don't know how to x", "not enough inputs to x" and the
   rest (UCBLogo's wording), and err_procref, a procedure as they name
   it. In code bank BANK_CONTROL (9, with unwind.c's helpers), out of
   resident RAM: they run only when an error is reported (2026-12-29,
   room in low RAM for Forth inside Logo). Resident code and other banks
   reach them through far.c's stubs (err_no_value -> err_no_value_impl
   ...); each builds the message with error.c's resident err_begin,
   err_str, err_putc, then throws (err_throw: it longjmps, so a stub
   never returns). */
#if defined(HAL_X16)
#pragma clang section text = ".bank9.text" rodata = ".bank9.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/printer.h"
#include "prims/prims.h"

void err_obj_impl(obj o);        /* unwind.c, in this bank */
void err_prim_name_impl(void);
static NORETURN void err_bad_impl(obj value, uint8_t code);

/* a procedure as messages name it: a primitive by its name, a template
   with its brackets, a procedure by its word */
BANKED_ENTRY void err_procref_impl(obj p)
{
    if (IS_FIX(p))
        err_str(prim_name((uint16_t)fixval(p)));
    else if (is_tag(p, T_PROC))   /* a template shows with its brackets; a
                                     WHEN handler as WHEN [condition] */
        print_obj(node_a(p), (node_extra(p) & PF_RUN) != 0, err_putc);
    else
        print_obj(p, false, err_putc);
}

/* "x has no value" (11) */
BANKED_ENTRY void err_no_value_impl(obj word)
{
    err_begin();
    err_code = 11;
    print_obj(word, false, err_putc);
    err_str(" has no value");
    err_throw();
}

/* "I don't know how to x" (13): no such procedure */
BANKED_ENTRY void err_dont_know_impl(obj word)
{
    err_begin();
    err_code = 13;
    err_str("I don't know how to ");
    print_obj(word, false, err_putc);
    err_throw();
}

/* "not enough inputs to x" (6) */
BANKED_ENTRY void err_not_enough_impl(obj procref)
{
    err_begin();
    err_code = 6;
    err_str("not enough inputs to ");
    err_procref_impl(procref);
    err_throw();
}

/* "too many inputs to x" (8) */
BANKED_ENTRY void err_too_many_impl(obj procref)
{
    err_begin();
    err_code = 8;
    err_str("too many inputs to ");
    err_procref_impl(procref);
    err_throw();
}

/* "x didn't output to y" (5): an input that gave no value */
BANKED_ENTRY void err_didnt_output_impl(obj callee, obj caller)
{
    err_begin();
    err_code = 5;
    err_procref_impl(callee);
    err_str(" didn't output to ");
    err_procref_impl(caller);
    err_throw();
}

/* "You don't say what to do with x": a value nothing used */
BANKED_ENTRY void err_dont_say_impl(obj value)
{
    err_begin();
    /* UCBLogo: 30 for a value left in a procedure, 9 at top level */
    err_code = eval_current_proc() != NIL ? 30 : 9;
    err_str("You don't say what to do with ");
    err_obj_impl(value);
    err_throw();
}

/* code 7: UCBLogo's "recoverable" bad input (another value might do) */
BANKED_ENTRY void err_bad_input_impl(obj value) { err_bad_impl(value, 7); }

/* code 4: a value that can't work, e.g. dividing by zero, an item
   number past the end */
BANKED_ENTRY void err_bad_value_impl(obj value) { err_bad_impl(value, 4); }

/* "p doesn't like x as input", p the running primitive (or operator,
   written as one: unwind.c err_prim_name_impl) */
static void err_bad_impl(obj value, uint8_t code)
{
    err_begin();
    err_code = code;
    err_prim_name_impl();   /* "sum", or "+" if written so (unwind.c) */
    err_str(" doesn't like ");
    err_obj_impl(value);
    err_str(" as input");
    err_throw();
}
