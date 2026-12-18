/*
 * debug.c — TRACE and STEP's reports, and PAUSE / CONTINUE's frames.
 * Code bank BANK_EVALSLOW (19), through far.c wrappers; the evaluator
 * calls the hooks only while dbg_on is set (TRACE or STEP has been used),
 * so a program that uses neither pays one byte test per call and line.
 *
 * Traced and stepped are flags on a name (WF_TRACED, WF_STEPPED on its
 * canonical word), like BURY's: they cover a procedure, a variable and a
 * property list of that name together. The reports follow UCBLogo's:
 *   ( fact 3 )          a traced procedure called, indented one space
 *    ( fact 2 )         for each traced call it is inside
 *    fact outputs 2     ... and returning ("fact stops" with no value)
 *   Make "v 2  in l     MAKE of a traced variable, then the line
 *   Pprop "p "a 1       PPROP of a traced property list
 * and a stepped procedure shows each line as a list before running it,
 * then waits for Return.
 *
 * PAUSE and CONTINUE are in core/pause.c (bank 17: this one is full).
 * PAUSE pushes [prev pause_at][proc][rp][K_PAUSE] and a K_DONE that makes
 * the machine return to the REPL, which then reads lines with the
 * procedure's name as the prompt and runs them above the frame: the
 * procedure's local variables are the ones in force (shallow binding).
 * CONTINUE unwinds to the frame, takes it away and gives its input, if
 * any, to whatever was waiting for PAUSE's value. An error in a pause
 * unwinds only to the frame (pause_reset); THROW "TOPLEVEL ends every
 * pause. The machine never calls itself: each line typed in a pause is
 * run by the REPL's own call of it.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank19.text" rodata = ".bank19.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/eval.h"
#include "core/evalint.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/parse.h"
#include "core/printer.h"
#include "core/stack.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"

obj current_line(void);   /* far.c: the running line of frame eval_fp */

static uint8_t flags_of(obj name)
{
    return is_word(name) ? node_extra(word_canon(name)) : 0;
}

/* a frame's procedure's name flags (0 for a template or WHEN handler) */
static uint8_t frame_flags(uint16_t f)
{
    obj p = sget(f - F_PROC);
    return is_tag(p, T_PROC) ? flags_of(node_a(p)) : 0;
}

static uint16_t prev_frame(uint16_t f) { return stack_dec(sget(f - F_PREV_FP)); }

static void put(char c) { con_putc(c); }

/* a value as in the reports: SHOW's form, a word with a quote */
static void show_val(obj v)
{
    if (is_word(v))
        put('"');
    print_obj(v, true, con_putc);   /* resident: bank.h rule 5 */
}

/* one space for each traced call below frame f's */
static void indent(void)
{
    for (uint16_t f = prev_frame(eval_fp); f != NONE; f = prev_frame(f))
        if (frame_flags(f) & WF_TRACED)
            put(' ');
}

static void put_name(uint16_t f)
{
    print_obj(node_a(sget(f - F_PROC)), false, con_putc);   /* resident: bank.h rule 5 */
}

/* just called (frame eval_fp), inputs still in pargs[0..pargc-1] */
static void enter(void)
{
    if (!(frame_flags(eval_fp) & WF_TRACED))
        return;
    indent();
    con_puts(BSTR("( "));
    put_name(eval_fp);
    /* the inputs as given: with optional and rest inputs (PF_VAR), not
       the missing optional ones (UNBOUND until their defaults run), and
       the rest input's list as the inputs it holds */
    obj p = sget(eval_fp - F_PROC);
    obj items = (node_extra(p) & PF_VAR) ? cdr(proc_formals(p)) : NIL;
    for (uint8_t i = 0; i < pargc; ++i) {
        obj v = pargs[i], it = items == NIL ? NIL : car(items);
        items = items == NIL ? NIL : cdr(items);
        if (v == UNBOUND)
            continue;
        if (is_cons(it) && cdr(it) == NIL) {   /* the rest input */
            for (; v != NIL; v = cdr(v)) {
                put(' ');
                show_val(car(v));
            }
            continue;
        }
        put(' ');
        show_val(v);
    }
    con_puts(BSTR(" )\n"));
}

/* returning from frame eval_fp with v (NOVALUE: it stopped) */
static void leave(obj v)
{
    if (!(frame_flags(eval_fp) & WF_TRACED))
        return;
    indent();
    put_name(eval_fp);
    if (v == NOVALUE) {
        con_puts(BSTR(" stops\n"));
    } else {
        con_puts(BSTR(" outputs "));
        show_val(v);
        put('\n');
    }
}

/* a call of proc may not reuse the frame (a tail call) if either is
   traced: each call gets its report and its return */
static bool keep(obj proc)
{
    return ((flags_of(node_a(proc)) | frame_flags(eval_fp)) & WF_TRACED) != 0;
}

/* tree is about to run; at the top of a stepped procedure's body
   ([rem][K_SEQ_*] just above the frame) and the first of its line, show
   the line and wait for Return */
static void line(obj tree)
{
    if (eval_fp == NONE || sp != eval_fp + 3 || !is_node(tree) ||
        !(node_extra(tree) & TC_LINE) || !(frame_flags(eval_fp) & WF_STEPPED))
        return;
    print_obj(current_line(), true, con_putc);   /* resident: bank.h rule 5 */
    struct prim rd = {p_readrawline, 0, CTL_NONE, BANK_REPL};   /* resident */
    prim_call(&rd);
}

/* MAKE (n 2) or PPROP (n 3) has set pargs[0]'s value or property */
static void assign(uint8_t n)
{
    if (!(flags_of(pargs[0]) & WF_TRACED))
        return;
    con_puts(n == 2 ? BSTR("Make") : BSTR("Pprop"));
    for (uint8_t i = 0; i < n; ++i) {
        put(' ');
        show_val(pargs[i]);
    }
    if (eval_fp != NONE) {
        con_puts(BSTR("  in "));
        put_name(eval_fp);
        put('\n');
        print_obj(current_line(), true, con_putc);   /* resident: bank.h rule 5 */
    }
    put('\n');
}

/* the evaluator's hooks, one entry (far.c dbg_hook): DBG_ENTER just
   after a call (x the body's first tree), DBG_LEAVE returning x,
   DBG_KEEP (non-NIL: no tail call of procedure x), DBG_LINE (tree x
   about to run), DBG_ASSIGN (MAKE or PPROP, x the number of inputs) */
BANKED_ENTRY obj dbg_hook_impl(uint8_t op, obj x)
{
    switch (op) {
    case DBG_ENTER:
        enter();
        line(x);
        break;
    case DBG_LEAVE:
        leave(x);
        break;
    case DBG_KEEP:
        return keep(x) ? w_true : NIL;
    case DBG_LINE:
        line(x);
        break;
    default:
        assign((uint8_t)fixval(x));
    }
    return NIL;
}
