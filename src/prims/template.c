/*
 * template.c — turning APPLY / INVOKE templates into procedures (Step 5d).
 * Runs from code bank BANK_LOOPS; entered through template_setup (far.c)
 * from the evaluator, which then calls the result like any procedure;
 * FOREACH (loops.c, same bank) uses template_prepare.
 *
 * A word template names a procedure and is handled by the evaluator. A
 * list template becomes an anonymous T_PROC (its "name" is the template,
 * for error messages):
 *
 *   [? * 2]  [?1 + ?2]       explicit slots: inputs ?1 .. ?n, and ? (= ?1);
 *                            the parser reads a bare ?, ?N or # that isn't
 *                            a procedure as a variable (parse.c)
 *   [[x y] :x + :y]          named slots (lambda form): one line, run like
 *                            RUN, so its last value is the output
 *   [[x] [print :x] [op 1]]  procedure text: every member after the
 *                            names is a list; each is a line of the body
 *
 * Templates with slots and the lambda form carry PF_RUN, so the evaluator
 * runs their body like RUN (a value left at the end is the output).
 * Built procedures are cached by (template, number of inputs); the cache
 * is a GC root (eval.c marks it), so a template used by MAP over a long
 * list is parsed once even across collections.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank8.text" rodata = ".bank8.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/parse.h"
#include "core/word.h"
#include "prims/prims.h"

obj tmpl_cache[2 * TMPL_CACHE];    /* template, procedure pairs */
uint8_t tmpl_cache_n[TMPL_CACHE];  /* number of inputs of each */
static uint8_t tmpl_next;          /* round-robin replacement */

/* the word ?k (1 <= k < ARGS_MAX), or ? for k == 0. Comparisons, not
   division: a division (even as a subtraction loop, which the compiler
   recognises) links a runtime routine into low RAM. */
static obj slot_word(uint8_t k)
{
    char buf[3];
    uint8_t len = 0;
    buf[len++] = '?';
    uint8_t tens = k >= 30 ? 3 : k >= 20 ? 2 : k >= 10 ? 1 : 0;
    k = (uint8_t)(k - (tens == 3 ? 30 : tens == 2 ? 20 : tens ? 10 : 0));
    if (tens)
        buf[len++] = (char)('0' + tens);
    if (k || tens)
        buf[len++] = (char)('0' + k);
    return intern(buf, len);
}

static bool all_lists(obj l)
{
    for (; l != NIL; l = cdr(l))
        if (!is_list(car(l)))
            return false;
    return true;
}

static obj template_proc(obj t, uint8_t n)
{
    for (uint8_t i = 0; i < TMPL_CACHE; ++i)
        if (tmpl_cache[2 * i] == t && tmpl_cache_n[i] == n)
            return tmpl_cache[2 * i + 1];

    lbuild fl;
    lb_init(&fl);
    obj lines = NIL;
    PROTECT(t);
    PROTECT(fl.head);
    PROTECT(lines);
    uint8_t flags;
    obj first = car(t);
    if (is_list(first)) {
        /* named slots: [x y] or [:x :y] */
        for (; first != NIL; first = cdr(first)) {
            obj f = car(first);
            if (!is_word(f) || (node_extra(f) & WF_QUOTE))
                err_bad_input(t);
            lb_add(&fl, (node_extra(f) & WF_COLON) ? node_c(f) : f);
        }
        obj rest = cdr(t);
        if (all_lists(rest)) {
            lines = rest;   /* procedure text */
            flags = 0;
        } else {
            lines = cons(rest, NIL);   /* lambda: one line, value passes out */
            flags = PF_RUN;
        }
    } else {
        /* explicit slots: ?1 .. ?n, then ? as another name for ?1 */
        for (uint8_t k = 1; k <= n; ++k)
            lb_add(&fl, slot_word(k));
        lb_add(&fl, slot_word(0));
        lines = cons(t, NIL);
        flags = PF_RUN | PF_SLOTS;
    }
    obj p = node_new(T_PROC, t, cons(fl.head, cons(lines, NIL)), NIL);
    node_set_extra(p, (uint8_t)(flags | list_length(fl.head)));
    UNPROTECT(3);

    uint8_t i = tmpl_next;
    tmpl_next = (uint8_t)((i + 1) & (TMPL_CACHE - 1));
    tmpl_cache[2 * i] = t;
    tmpl_cache[2 * i + 1] = p;
    tmpl_cache_n[i] = n;
    return p;
}

/* APPLY template list / (INVOKE template input ...): leave the inputs in
   pargs[0..pargc-1] and return the procedure to run on them (a primitive
   index or a T_PROC), after checking the number of inputs. */
obj template_prepare(obj t, uint8_t n);

BANKED_ENTRY obj template_setup_impl(bool is_apply)
{
    obj t = pargs[0];
    uint8_t n = 0;
    PROTECT(t);
    if (is_apply) {
        obj l = pargs[1];
        if (!is_list(l)) {
            /* the template first, as UCBLogo: "I don't know how to abc" */
            if (num_is_number_obj(t) ||
                (is_word(t) && word_proc(t) == NIL && proc_autoload(t) == NIL))
                err_dont_know(t);
            err_bad_input(l);
        }
        for (; l != NIL; l = cdr(l)) {
            if (n >= ARGS_MAX - 1)   /* room for ? below */
                err_too_many(mkfix(cur_prim));
            pargs[n++] = car(l);   /* nothing allocates in this loop */
        }
    } else {
        n = (uint8_t)(pargc - 1);
        if (n >= ARGS_MAX - 1)
            err_too_many(mkfix(cur_prim));
        for (uint8_t i = 0; i < n; ++i)
            pargs[i] = pargs[i + 1];
    }
    pargc = n;
    UNPROTECT(1);
    return template_prepare(t, n);
}

/* The procedure to run template t on the n inputs in pargs[0..n-1]
   (pargc == n): a primitive index or a T_PROC, after checking the number
   of inputs. A ? template also gets ? (= ?1) as one more input. */
obj template_prepare(obj t, uint8_t n)
{
    obj proc;
    uint8_t min, max;
    PROTECT(t);
    if (num_is_number_obj(t)) {   /* a word, but never a procedure */
        err_dont_know(t);
    } else if (is_word(t)) {
        proc = word_proc(t);
        if (proc == NIL)
            proc = proc_autoload(t);
        if (proc == NIL)
            err_dont_know(t);
    } else if (is_cons(t)) {
        proc = template_proc(t, n);
        if (node_extra(proc) & PF_SLOTS) {
            pargs[n] = n ? pargs[0] : UNBOUND;   /* ? is ?1 */
            pargc = ++n;
        }
    } else {
        err_bad_input(t);
    }
    uint8_t dflt;
    procref_arity(proc, &dflt, &min, &max);
    if (IS_FIX(proc))
        cur_prim = (uint16_t)fixval(proc);
    if (n < min)
        err_not_enough(proc);
    if (n > max)
        err_too_many(proc);
    UNPROTECT(1);
    return proc;
}

/* ---- calls of procedures with optional / rest inputs ------------------ */

/* A call of a PF_VAR procedure with the pargc inputs in pargs: arrange
   pargs to match its input names (missing optional inputs UNBOUND, the
   rest input a list), and output the MAKE trees that give the missing
   optional inputs their defaults, to run before the body (NIL if none).
   Missing inputs are always the last optional ones, so the trees are a
   tail of the list for all of them, which is built once per defgen. */
BANKED_ENTRY obj vararg_setup_impl(obj p)
{
    obj formals = proc_formals(p);
    obj vinfo = car(formals);
    uint8_t nreq = (uint8_t)(fixval(car(vinfo)) & 31);
    uint8_t nopt = 0, rest = 0;
    for (obj i = cdr(formals); i != NIL; i = cdr(i))
        if (is_cons(car(i))) {
            if (cdr(car(i)) == NIL)
                rest = 1;
            else
                ++nopt;
        }
    uint8_t n = pargc, k = (uint8_t)(nreq + nopt);
    if (rest) {
        lbuild lb;
        lb_init(&lb);
        PROTECT(lb.head);
        for (uint8_t i = k; i < n; ++i)
            lb_add(&lb, pargs[i]);
        UNPROTECT(1);
        pargs[k] = lb.head;
    }
    for (uint8_t i = n; i < k; ++i)
        pargs[i] = UNBOUND;   /* given by the default below */
    pargc = (uint8_t)(k + rest);
    if (n >= k)
        return NIL;

    obj dc = cdr(cdr(vinfo));
    if (dc == NIL || car(dc) != mkfix((int16_t)defgen)) {
        lbuild d;
        lb_init(&d);
        PROTECT(d.head);
        obj w_make = intern_cstr(BSTR("make"));
        char buf[WORD_MAX + 1];
        for (obj i = cdr(formals); i != NIL; i = cdr(i)) {
            obj x = car(i);
            if (!is_cons(x) || cdr(x) == NIL)
                continue;
            /* make "name expression */
            buf[0] = '"';
            uint8_t len = word_text(car(x), buf + 1);
            obj toks = cons(intern(buf, (uint8_t)(len + 1)), cdr(x));
            toks = cons(w_make, toks);
            lb_add(&d, car(treeify_list(toks)));
        }
        dc = cons(mkfix((int16_t)defgen), d.head);
        node_set_b(cdr(vinfo), dc);
        UNPROTECT(1);
    }
    obj t = cdr(dc);
    for (uint8_t i = (uint8_t)(n - nreq); i > 0; --i)
        t = cdr(t);
    return t;
}
