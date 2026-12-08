/*
 * parse.c — "treeify": turn a runparsed token list into call trees.
 *
 *   [print 3 + 4 * :x]  ->  (TCALL print (TCALL sum 3 (TCALL product 4 (TVAR x))))
 *
 * Logo can only be parsed knowing each procedure's number of inputs, so
 * trees are built just before a line first runs and cached in procedures
 * until any procedure is redefined (defgen changes).
 *
 * Precedence, lowest first:  = < > <= >= <>   then  + -   then  * /
 * then unary minus. Arguments to a prefix call are full infix expressions.
 *
 * This is the only recursive part of the evaluator; depth is limited by
 * expression nesting within one line, not by Logo procedure calls.
 *
 * Runs from code bank BANK_FRONT; treeify_list and proc_cache are entered
 * through the FAR wrappers in far.c.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank1.text" rodata = ".bank1.rodata"
#endif

#include "core/parse.h"
#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/reader.h"
#include "core/word.h"
#include "prims/prims.h"

uint16_t defgen;

static obj cur;          /* token cursor */
static uint8_t depth;
#define DEPTH_MAX 24

static const struct {
    obj *word;
    uint8_t prec;
    uint8_t prim;
} infix[] = {
    {&w_eq, 1, P_EQUALP},     {&w_lt, 1, P_LESSP},          {&w_gt, 1, P_GREATERP},
    {&w_le, 1, P_LESSEQUALP}, {&w_ge, 1, P_GREATEREQUALP},  {&w_ne, 1, P_NOTEQUALP},
    {&w_plus, 2, P_SUM},      {&w_minus, 2, P_DIFFERENCE},
    {&w_star, 3, P_PRODUCT},  {&w_slash, 3, P_QUOTIENT},
};
#define NINFIX (sizeof infix / sizeof infix[0])

static int8_t infix_index(obj w)
{
    if (!is_word(w))
        return -1;
    for (uint8_t i = 0; i < NINFIX; ++i)
        if (*infix[i].word == w)
            return (int8_t)i;
    return -1;
}

void procref_arity(obj p, uint8_t *dflt, uint8_t *min, uint8_t *max)
{
    if (IS_FIX(p)) {
        const struct prim *pr = &prims[fixval(p)];
        *dflt = pr->dflt;
        *min = pr->min;
        *max = pr->max;
    } else {
        *dflt = *min = *max = node_extra(p) & PF_NARGS;
    }
}

/* see T_TCALL in obj.h: up to two inputs are kept in the node itself */
static obj mkcall(obj procref, obj args, uint8_t n)
{
    obj t = n > 2 ? node_new(T_TCALL, procref, args, NIL)
          : node_new(T_TCALL, procref, n > 0 ? car(args) : NIL,
                     n > 1 ? car(cdr(args)) : NIL);
    node_set_extra(t, n);
    return t;
}

static obj parse_expr(void);

/* ?, ?<digits> or # (words of at most 4 characters: one T_STR chunk) */
static bool is_slot_word(obj w)
{
    obj s = node_a(w);
    if (node_c(s) != NIL)
        return false;
    uint8_t n = node_extra(s);
    char c = (char)node_byte(s, 2);
    if (n == 1)
        return c == '?' || c == '#';
    if (c != '?')
        return false;
    for (uint8_t k = 1; k < n; ++k) {
        c = (char)node_byte(s, (uint8_t)(2 + k));
        if (c < '0' || c > '9')
            return false;
    }
    return true;
}

static obj parse_call(obj word, bool paren)
{
    obj procref = word_proc(word);
    if (procref == NIL)
        err_dont_know(word);
    uint8_t dflt, min, max;
    procref_arity(procref, &dflt, &min, &max);

    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    PROTECT(procref);
    uint8_t n = 0;
    if (paren) {
        while (cur != NIL && car(cur) != w_rparen) {
            if (n >= ARGS_MAX)
                err_too_many(procref);
            lb_add(&lb, parse_expr());
            ++n;
        }
        if (cur == NIL)
            err_simple("')' missing");
        cur = cdr(cur);
        if (n < min)
            err_not_enough(procref);
        if (n > max)
            err_too_many(procref);
    } else {
        for (; n < dflt; ++n) {
            if (cur == NIL || car(cur) == w_rparen)
                err_not_enough(procref);
            lb_add(&lb, parse_expr());
        }
    }
    obj t = mkcall(procref, lb.head, n);
    UNPROTECT(2);
    return t;
}

static obj parse_primary(void)
{
    obj t = car(cur);
    cur = cdr(cur);

    if (IS_FIX(t) || is_tag(t, T_INT) || is_tag(t, T_FLOAT))
        return t;
    if (is_list(t))
        return node_new(T_TCONST, t, NIL, NIL);
    if (is_array(t)) {
        /* each evaluation of {...} makes a new array (as UCBLogo) */
        obj c = node_new(T_TCONST, t, NIL, NIL);
        return mkcall(mkfix(P_ARRAYLIT), cons(c, NIL), 1);
    }
    if (!is_word(t))
        err_simple("Internal error: bad token");

    if (t == w_lparen) {
        /* "(proc a b c)" passes a variable number of inputs, unless an
           infix operator follows the name: "(xcor > 3)" is an expression */
        obj w = cur != NIL ? car(cur) : NIL;
        obj after = (w != NIL && cdr(cur) != NIL) ? car(cdr(cur)) : NIL;
        if (is_word(w) && infix_index(w) < 0 && word_proc(w) != NIL &&
            !(node_extra(w) & (WF_QUOTE | WF_COLON)) && infix_index(after) < 0) {
            cur = cdr(cur);
            return parse_call(w, true);
        }
        obj e = parse_expr();
        if (cur == NIL || car(cur) != w_rparen)
            err_simple("')' missing");
        cur = cdr(cur);
        return e;
    }
    if (t == w_rparen)
        err_simple("unexpected ')'");

    uint8_t f = node_extra(t);
    if (f & WF_QUOTE)
        return node_new(T_TCONST, node_c(t), NIL, NIL);
    if (f & WF_COLON) {
        obj w = node_c(t);
        obj b = word_bind(w);
        if (b == NIL)
            err_dont_know(t);
        return node_new(T_TVAR, b, w, NIL);
    }
    int8_t ii = infix_index(t);
    if (ii >= 0)
        err_not_enough(mkfix(infix[ii].prim));
    /* numeric words the reader kept as spelled, like 1e5 or 3.0 */
    num n;
    if (num_of(t, &n))
        return num_make(&n);
    /* template slots ? ?1 ?2 ... and # are variables (see template.c),
       unless someone has defined a procedure by that name */
    if (word_proc(t) == NIL && is_slot_word(t))
        return node_new(T_TVAR, word_bind(t), t, NIL);
    return parse_call(t, false);
}

static obj parse_unary(void)
{
    if (cur == NIL)
        err_simple("')' missing");
    /* "-" with no left operand ("print - 3") is also unary minus */
    if (car(cur) == w_uminus || car(cur) == w_minus) {
        cur = cdr(cur);
        if (cur == NIL)
            err_not_enough(mkfix(P_MINUS));
        obj a = parse_unary();
        return mkcall(mkfix(P_MINUS), cons(a, NIL), 1);
    }
    return parse_primary();
}

static obj parse_infix(uint8_t minprec)
{
    if (++depth > DEPTH_MAX)
        err_simple("Expression too complex");
    obj left = parse_unary();
    PROTECT(left);
    while (cur != NIL) {
        int8_t ii = infix_index(car(cur));
        if (ii < 0 || infix[ii].prec < minprec)
            break;
        cur = cdr(cur);
        if (cur == NIL)
            err_not_enough(mkfix(infix[ii].prim));
        obj right = parse_infix((uint8_t)(infix[ii].prec + 1));
        left = mkcall(mkfix(infix[ii].prim), cons(left, cons(right, NIL)), 2);
    }
    UNPROTECT(1);
    --depth;
    return left;
}

static obj parse_expr(void) { return parse_infix(1); }

static obj treeify(obj toks)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    PROTECT(toks);
    cur = toks;
    depth = 0;
    while (cur != NIL)
        lb_add(&lb, parse_expr());
    UNPROTECT(2);
    return lb.head;
}

BANKED_ENTRY obj treeify_list_impl(obj list)
{
    obj toks = runparse(list);
    return treeify(toks);
}

/* ---- procedures ------------------------------------------------------ */

BANKED_ENTRY void proc_define_impl(obj name, obj formals, obj lines)
{
    PROTECT(name);
    PROTECT(formals);
    PROTECT(lines);
    obj b = word_bind(name);
    if (b == NIL || !is_word(name))
        err_bad_input(name);
    if (IS_FIX(node_b(b))) {
        err_begin();
        err_obj(name);
        err_str(" is a primitive");
        err_throw();
    }
    PROTECT(b);
    obj p = node_new(T_PROC, name, cons(formals, lines), NIL);
    node_set_extra(p, (uint8_t)list_length(formals));
    node_set_b(b, p);
    defgen = (uint16_t)((defgen + 1) & 0x3FFF);
    UNPROTECT(4);
}

BANKED_ENTRY obj proc_cache_impl(obj p)
{
    obj c = node_c(p);
    if (c != NIL && car(c) == mkfix((int16_t)defgen))
        return cdr(c);

    PROTECT(p);
    lbuild binds, trees;
    lb_init(&binds);
    lb_init(&trees);
    PROTECT(binds.head);
    PROTECT(trees.head);

    for (obj f = car(node_b(p)); f != NIL; f = cdr(f))
        lb_add(&binds, word_bind(car(f)));

    for (obj l = cdr(node_b(p)); l != NIL; l = cdr(l)) {
        obj t = treeify_list(car(l));
        if (t == NIL)
            continue;
        if (trees.head == NIL)
            trees.head = t;
        else
            node_set_b(trees.tail, t);
        while (cdr(t) != NIL)
            t = cdr(t);
        trees.tail = t;
    }

    obj inner = cons(binds.head, trees.head);
    node_set_c(p, cons(mkfix((int16_t)defgen), inner));
    UNPROTECT(3);
    return inner;
}
