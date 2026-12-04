/*
 * eval.c — the evaluator.
 *
 * A loop with two modes and an explicit stack in banked RAM, so a Logo
 * program can recurse thousands of levels deep without touching the
 * 6502's 256-byte hardware stack:
 *
 *   EVAL  evaluate the tree in `expr`
 *   RET   pop a continuation code and hand it the value in `val`
 *
 * Stack frames (top of stack on the right):
 *
 *   argument collection  [tree][v1..vk][tree][rem][K_ARG]
 *   instruction list     [rem][K_SEQ_STMT | K_SEQ_RUN]
 *   procedure call       [prev_fp][prev_rp][proc][saved][K_PROCRET]  <- fp
 *   repeat               [prev_rp][count][i][trees][K_REPEAT]        <- rp
 *   top level            [K_DONE]
 *
 * Variables use shallow dynamic binding: a binding node holds the current
 * value, and each procedure frame keeps an alist of (binding . old value)
 * to restore when it returns. Calls in tail position (last instruction of
 * a body, or the input to OUTPUT) reuse the caller's frame.
 *
 * Every stack entry is a handle or a fixnum, so the GC can scan it blindly.
 */
#include "core/eval.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/parse.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

#define K_DONE     FIXC(1)
#define K_ARG      FIXC(2)
#define K_SEQ_STMT FIXC(3)   /* a value left over is an error          */
#define K_SEQ_RUN  FIXC(4)   /* the last value is passed to the caller */
#define K_PROCRET  FIXC(5)
#define K_REPEAT   FIXC(6)

#define NONE 0xFFFFu

static obj expr, val;
static uint16_t fp = NONE, rp = NONE;
static bool eval_mode;

obj pargs[ARGS_MAX];
uint8_t pargc;
uint8_t cur_prim;

static inline obj enc(uint16_t i) { return mkfix(i == NONE ? -1 : (int16_t)i); }
static inline uint16_t dec(obj o)
{
    int16_t v = fixval(o);
    return v < 0 ? NONE : (uint16_t)v;
}

/* ---- list -> trees cache (for RUN, IF, REPEAT lists) ----------------- */

#define LC_SIZE 16
static obj lc_list[LC_SIZE], lc_trees[LC_SIZE];
static uint16_t lc_gen[LC_SIZE];

static obj list_trees(obj list)
{
    if (list == NIL)
        return NIL;
    uint8_t slot = (uint8_t)((list ^ (list >> 4)) & (LC_SIZE - 1));
    if (lc_list[slot] == list && lc_gen[slot] == defgen)
        return lc_trees[slot];
    obj t = treeify_list(list);
    lc_list[slot] = list;
    lc_trees[slot] = t;
    lc_gen[slot] = defgen;
    return t;
}

void eval_gc_before(void)
{
    /* handles may be reused after a collection, so forget the cache */
    for (uint8_t i = 0; i < LC_SIZE; ++i)
        lc_list[i] = lc_trees[i] = NIL;
}

void eval_gc_mark(void)
{
    gc_mark(expr);
    gc_mark(val);
    for (uint8_t i = 0; i < pargc; ++i)
        gc_mark(pargs[i]);
    for (uint16_t i = 0; i < sp; ++i)
        gc_mark(sget(i));
}

/* ---- helpers --------------------------------------------------------- */

static void start_seq(obj trees, obj code)
{
    if (trees == NIL) {
        val = NOVALUE;
        eval_mode = false;
        return;
    }
    spush(cdr(trees));
    spush(code);
    expr = car(trees);
    eval_mode = true;
}

static bool in_alist(obj key, obj alist)
{
    for (; alist != NIL; alist = cdr(alist))
        if (car(car(alist)) == key)
            return true;
    return false;
}

static void save_binding(obj b)
{
    /* saved list lives in the frame at fp-1, so it stays rooted */
    obj saved = sget(fp - 1);
    if (in_alist(b, saved))
        return;
    sset(fp - 1, cons(cons(b, node_a(b)), saved));
}

static void restore_frame(uint16_t f)
{
    for (obj s = sget(f - 1); s != NIL; s = cdr(s)) {
        obj pr = car(s);
        node_set_a(car(pr), cdr(pr));
    }
}

static obj as_runlist(obj x)
{
    if (is_list(x))
        return x;
    if (is_word(x) || num_is_number_obj(x))
        return cons(x, NIL);
    err_bad_input(x);
}

static bool truth(obj x)
{
    if (is_word(x)) {
        obj c = word_canon(x);
        if (c == w_true)
            return true;
        if (c == w_false)
            return false;
    }
    err_bad_input(x);
}

static bool is_output_call(obj tree)
{
    obj p = node_a(tree);
    return IS_FIX(p) && prims[fixval(p)].ctl == CTL_OUTPUT;
}

/* ---- procedure call -------------------------------------------------- */

static void user_call(obj proc)
{
    obj cache = proc_cache(proc);
    PROTECT(cache);
    obj binds = car(cache);

    bool tail = false;
    if (fp != NONE) {
        if (sp >= 3 && sget(sp - 1) == K_ARG) {
            /* the input to OUTPUT: nothing else happens in this frame */
            if (cdr(sget(sp - 2)) == NIL && is_output_call(sget(sp - 3)))
                tail = true;
        } else {
            /* last instruction of the body (possibly inside RUN/IF lists) */
            uint16_t j = sp;
            while (j >= 2 && (sget(j - 1) == K_SEQ_STMT || sget(j - 1) == K_SEQ_RUN) &&
                   sget(j - 2) == NIL)
                j -= 2;
            if (j == fp + 1)
                tail = true;
        }
    }

    if (tail) {
        sp = fp + 1;
        rp = dec(sget(fp - 3));
        sset(fp - 2, proc);
    } else {
        spush(enc(fp));
        spush(enc(rp));
        spush(proc);
        spush(NIL);
        spush(K_PROCRET);
        fp = sp - 1;
    }
    for (obj b = binds; b != NIL; b = cdr(b))
        save_binding(car(b));
    uint8_t i = 0;
    for (obj b = binds; b != NIL; b = cdr(b))
        node_set_a(car(b), pargs[i++]);
    pargc = 0;
    UNPROTECT(1);
    start_seq(cdr(cache), K_SEQ_STMT);
}

/* ---- control primitives ---------------------------------------------- */

static void run_list(obj list)
{
    obj t = list_trees(as_runlist(list));
    pargc = 0;
    start_seq(t, K_SEQ_RUN);
}

static void control(uint8_t ctl)
{
    switch (ctl) {
    case CTL_RUN:
        run_list(pargs[0]);
        return;

    case CTL_IF:
    case CTL_IFELSE: {
        bool c = truth(pargs[0]);
        if (c)
            run_list(pargs[1]);
        else if (pargc == 3)
            run_list(pargs[2]);
        else {
            pargc = 0;
            val = NOVALUE;
            eval_mode = false;
        }
        return;
    }

    case CTL_REPEAT: {
        num n;
        int32_t count;
        if (!num_of(pargs[0], &n) || !num_to_int(&n, &count))
            err_bad_input(pargs[0]);
        if (!is_list(pargs[1]))
            err_bad_input(pargs[1]);
        if (count <= 0 || pargs[1] == NIL) {
            pargc = 0;
            val = NOVALUE;
            eval_mode = false;
            return;
        }
        spush(enc(rp));
        spush(num_from_i32(count));
        spush(mkfix(1));
        obj t = list_trees(pargs[1]);
        spush(t);
        spush(K_REPEAT);
        rp = sp - 1;
        pargc = 0;
        start_seq(t, K_SEQ_STMT);
        return;
    }

    case CTL_STOP:
    case CTL_OUTPUT:
        if (fp == NONE) {
            err_begin();
            err_str("Can only use ");
            err_str(prims[cur_prim].name);
            err_str(" inside a procedure");
            err_throw();
        }
        val = ctl == CTL_OUTPUT ? pargs[0] : NOVALUE;
        pargc = 0;
        sp = fp + 1;
        eval_mode = false;
        return;
    }
}

static void apply(obj tree, uint8_t n)
{
    obj proc = node_a(tree);
    for (uint8_t i = 0; i < n; ++i)
        pargs[i] = sget((uint16_t)(sp - n + i));
    pargc = n;
    sp -= (uint16_t)(n + 1);

    if (!IS_FIX(proc)) {
        user_call(proc);
        return;
    }
    cur_prim = (uint8_t)fixval(proc);
    const struct prim *p = &prims[cur_prim];
    if (p->ctl != CTL_NONE) {
        control(p->ctl);
        return;
    }
    val = p->fn();
    pargc = 0;
    eval_mode = false;
}

/* ---- the machine ----------------------------------------------------- */

static void machine(void)
{
    for (;;) {
        if (eval_mode) {
            obj e = expr;
            if (!is_node(e)) {
                val = e;
                eval_mode = false;
                continue;
            }
            switch (node_tag(e)) {
            case T_TCONST:
                val = node_a(e);
                break;
            case T_TVAR:
                val = node_a(node_a(e));
                if (val == UNBOUND)
                    err_no_value(node_b(e));
                break;
            case T_TCALL: {
                obj args = node_b(e);
                spush(e);
                if (args == NIL) {
                    apply(e, 0);
                    continue;
                }
                spush(e);
                spush(args);
                spush(K_ARG);
                expr = car(args);
                continue;
            }
            default:
                val = e;   /* number */
                break;
            }
            eval_mode = false;
            continue;
        }

        obj k = spop();
        switch (k) {
        case K_DONE:
            return;

        case K_ARG: {
            obj rem = spop();
            obj tree = spop();
            if (val == NOVALUE)
                err_didnt_output(node_a(car(rem)), node_a(tree));
            spush(val);
            rem = cdr(rem);
            if (rem != NIL) {
                spush(tree);
                spush(rem);
                spush(K_ARG);
                expr = car(rem);
                eval_mode = true;
            } else {
                apply(tree, node_extra(tree));
            }
            break;
        }

        case K_SEQ_STMT:
        case K_SEQ_RUN: {
            obj rem = spop();
            if (val != NOVALUE && (rem != NIL || k == K_SEQ_STMT))
                err_dont_say(val);
            if (rem != NIL) {
                spush(cdr(rem));
                spush(k);
                expr = car(rem);
                eval_mode = true;
            }
            break;
        }

        case K_PROCRET:
            restore_frame(sp);   /* saved alist is at sp-1 */
            sp -= 4;
            rp = dec(sget(sp + 1));
            fp = dec(sget(sp));
            break;

        case K_REPEAT: {
            /* [prev_rp][count][i][trees] at sp-4 .. sp-1 */
            num n;
            int32_t i, count;
            num_of(sget(sp - 2), &n);
            num_to_int(&n, &i);
            num_of(sget(sp - 3), &n);
            num_to_int(&n, &count);
            if (++i > count) {
                rp = dec(sget(sp - 4));
                sp -= 4;
                val = NOVALUE;
            } else {
                sset(sp - 2, num_from_i32(i));
                obj t = sget(sp - 1);
                spush(K_REPEAT);
                start_seq(t, K_SEQ_STMT);
            }
            break;
        }

        default:
            err_simple("Internal error: bad continuation");
        }
    }
}

/* ---- public interface ------------------------------------------------ */

void eval_init(void)
{
    sp = 0;
    fp = rp = NONE;
    expr = val = NIL;
    pargc = 0;
}

void eval_line(obj tokens)
{
    PROTECT(tokens);
    obj trees = treeify_list(tokens);
    UNPROTECT(1);
    spush(K_DONE);
    start_seq(trees, K_SEQ_STMT);
    machine();
}

void eval_reset(void)
{
    while (fp != NONE) {
        restore_frame(fp);
        fp = dec(sget(fp - 4));
    }
    eval_init();
}

obj eval_current_proc(void) { return fp == NONE ? NIL : sget(fp - 2); }

void eval_local(obj word)
{
    if (fp == NONE)
        return;   /* at top level LOCAL has no effect */
    obj b = word_bind(word);
    if (b == NIL)
        err_bad_input(word);
    save_binding(b);
    node_set_a(b, UNBOUND);
}

obj eval_repcount(void) { return rp == NONE ? mkfix(-1) : sget(rp - 2); }
