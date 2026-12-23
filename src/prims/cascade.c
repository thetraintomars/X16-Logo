/*
 * cascade.c — CASCADE as a primitive (UCBLogo has it in its Logo
 * library; that version took about 27 ms a round on the X16). Code bank
 * BANK_CASCADE (22), through cascade_step (far.c) from loops.c, which
 * pushes the frame, makes # local (FOREACH's fields, so THROW and errors
 * put it back) and calls the templates (template_prepare, bank 8).
 *
 *   CASCADE endtest template startvalue
 *   (CASCADE endtest template1 start1 template2 start2 ... finaltemplate)
 *
 * As UCBLogo's library: endtest is a number of rounds (not negative) or
 * a template given the current values that ends the cascade when it
 * outputs TRUE; it is tested before each round, with # the number of
 * the round to come (1 first). Each round applies every template to all
 * the current values (?1 ?2 ...) and they become the next values. The
 * output is the final template (default [?1]) applied to the last
 * values.
 *
 * Frame fields (loops.c's layout; its comment lists them):
 *   f1 (final . templates)   f2 this round's templates from the one
 *                            being applied (NIL: none left)
 *   f3 # (a fixnum)          f6 the end test: a number, or a template
 *   f4/f5 #'s binding and old value, f0/f7 ?REST's (bound as FOREACH
 *   binds them, so unwind.c puts both back)
 *   f8 (values . the new values so far, newest first)
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank22.text" rodata = ".bank22.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

#define FRAME LOOP_FRAME
#define FIELD(i) ((uint16_t)(sp - 1 - (i)))
#define PHASE 0
#define F1 2
#define F2 3
#define F3 4
#define F4 5
#define F5 6
#define F6 7
#define F0 8
#define F7 9
#define F8 10
#define XPREV 11

static obj get(uint8_t i) { return stack_field(i); }
static void put(uint8_t i, obj v) { sset(FIELD(i), v); }

/* "[print ?] didn't output to cascade", as MAP says it */
static void didnt(obj t)
{
    err_begin();
    err_code = 5;
    err_obj(t);
    err_str(BSTR(" didn't output to "));
    err_str(prim_name(cur_prim));
    err_throw();
}

/* call template t on the list of values, then come back in phase ph */
static uint8_t call(obj t, obj vals, uint8_t ph)
{
    uint8_t n = 0;
    for (; vals != NIL; vals = cdr(vals)) {
        if (n == ARGS_MAX)
            err_bad_input(t);
        pargs[n++] = car(vals);
    }
    pargc = n;
    put(PHASE, mkfix(ph));
    loop_arg = t;   /* loops.c: template_prepare(loop_arg, pargc) */
    return LA_CALL;
}

/* start a round: its first template */
static uint8_t round(void)
{
    obj ts = cdr(get(F1));
    put(F2, ts);
    return call(car(ts), car(get(F8)), PH_CASC_ROUND);
}

/* before each round: # the round's number, and the end test */
static uint8_t test(void)
{
    obj hash = mkfix((int16_t)(fixval(get(F3)) + 1));
    put(F3, hash);
    node_set_a(get(F4), hash);
    obj lim = get(F6);
    obj vals = car(get(F8));
    if (!IS_FIX(lim))
        return call(lim, vals, PH_CASC_TEST);
    if (fixval(hash) > fixval(lim))
        return call(car(get(F1)), vals, PH_CASC_FINAL);
    return round();
}

/* after a template of the round gave v: the next, or the round's end */
static uint8_t taken(obj v)
{
    obj cell = get(F8);
    node_set_b(cell, cons(v, cdr(cell)));   /* v: the evaluator's val */
    obj left = cdr(get(F2));
    put(F2, left);
    if (left != NIL)
        return call(car(left), car(cell), PH_CASC_ROUND);
    /* the new values (ours, newest first) in order, in place */
    obj r = NIL, l = cdr(cell);
    while (l != NIL) {
        obj nx = cdr(l);
        node_set_b(l, r);
        r = l;
        l = nx;
    }
    node_set_a(cell, r);
    node_set_b(cell, NIL);
    return test();
}

BANKED_ENTRY uint8_t cascade_step_impl(obj v)
{
    uint8_t ph = (uint8_t)fixval(get(PHASE));
    if (ph == PH_CASCADE) {
        /* starting: loops.c has bound # (f4, f5); pargs as given */
        obj lim = pargs[0];
        num n;
        if (num_of(lim, &n)) {   /* rounds: its INT, as UCBLogo; not < 0 */
            float f = num_tof(&n);
            if (f < 0)
                err_bad_input(lim);
            lim = mkfix(f > 32000 ? 32000 : (int16_t)f);
        }
        put(F6, lim);
        uint8_t np = (uint8_t)((pargc - 1) >> 1);   /* template/start pairs */
        obj fin = pargc & 1 ? NIL : pargs[pargc - 1];
        put(F8, NIL);   /* gathering: the templates in f1, starts in f8 */
        put(F1, NIL);
        while (np--) {   /* from the last pair */
            put(F1, cons(pargs[1 + 2 * np], get(F1)));
            put(F8, cons(pargs[2 + 2 * np], get(F8)));
        }
        if (fin == NIL)
            fin = cons(intern(BSTR("?1"), 2), NIL);   /* [?1] */
        PROTECT(fin);
        put(F1, cons(fin, get(F1)));
        UNPROTECT(1);
        put(F8, cons(get(F8), NIL));
        put(F3, mkfix(0));
        return test();
    }
    if (v == NOVALUE)
        didnt(ph == PH_CASC_ROUND ? car(get(F2))
              : ph == PH_CASC_TEST ? get(F6) : car(get(F1)));
    if (ph == PH_CASC_ROUND)
        return taken(v);
    if (ph == PH_CASC_TEST) {
        obj c = is_word(v) ? word_canon(v) : NIL;
        if (c != w_true && c != w_false)
            err_bad_input(v);
        if (c == w_false)
            return round();
        return call(car(get(F1)), car(get(F8)), PH_CASC_FINAL);
    }
    /* PH_CASC_FINAL: v is the output (the evaluator's val: safe) */
    node_set_a(get(F4), get(F5));   /* # and ?REST as before */
    node_set_a(get(F0), get(F7));
    xp = stack_dec(get(XPREV));
    sp -= FRAME;
    loop_arg = v;
    return LA_DONE;
}
