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
 * Not recursive (see "expression parser" below): nesting is limited only
 * by the evaluator stack.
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
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

uint16_t defgen;

static obj cur;          /* token cursor */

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

/* ---- expression parser ---------------------------------------------
 *
 * Not recursive: C recursion on the 6502 is limited by its 256-byte
 * hardware stack, and nested brackets used to crash the X16. Pending
 * work is kept in frames on the evaluator stack (banked RAM), as the
 * evaluator does, so nesting is limited only by that stack. Frames (top
 * of stack on the right; codes are fixnums, the rest handles, so the GC
 * can scan them):
 *
 *   [minprec][PK_INFIX]                 infix expression, operand coming
 *   [minprec][left][op][PK_RIGHT]       right operand of infix op coming
 *   [PK_NEG]                            unary minus: negate what comes
 *   [PK_PAREN]                          ( expression ): ) expected next
 *   [proc][head][tail][n][PK_CALL]      inputs to a call (PK_PCALL when
 *                                       written (proc a b ...))
 *
 * Precedence, lowest first: = < > <= >= <>, then + -, then * /, then
 * unary minus. An input to a prefix call is a full infix expression.
 */
#define PK_INFIX FIXC(1)
#define PK_RIGHT FIXC(2)
#define PK_NEG   FIXC(3)
#define PK_PAREN FIXC(4)
#define PK_CALL  FIXC(5)
#define PK_PCALL FIXC(6)

/* Parse one expression from the token cursor; returns its tree. */
static obj parse_expr(void)
{
    uint16_t base = sp;
    obj v = NIL;   /* the last finished piece */
    PROTECT(v);

expr:   /* start an infix expression (minimum precedence 1) */
    spush(mkfix(1));
    spush(PK_INFIX);

operand:   /* unary minus signs, then one primary */
    for (;;) {
        if (cur == NIL)
            err_simple("')' missing");
        obj m = car(cur);
        /* "-" with no left operand ("print - 3") is also unary minus */
        if (m != w_uminus && m != w_minus)
            break;
        cur = cdr(cur);
        if (cur == NIL)
            err_not_enough(mkfix(P_MINUS));
        spush(PK_NEG);
    }
    {
        obj t = car(cur);
        cur = cdr(cur);
        if (IS_FIX(t) || is_tag(t, T_INT) || is_tag(t, T_FLOAT)) {
            v = t;
            goto done;
        }
        if (is_list(t)) {
            v = node_new(T_TCONST, t, NIL, NIL);
            goto done;
        }
        if (is_array(t)) {
            /* each evaluation of {...} makes a new array (as UCBLogo) */
            v = node_new(T_TCONST, t, NIL, NIL);
            v = mkcall(mkfix(P_ARRAYLIT), cons(v, NIL), 1);
            goto done;
        }
        if (!is_word(t))
            err_simple("Internal error: bad token");
        if (t == w_lparen) {
            /* "(proc a b c)" passes a variable number of inputs, unless
               an infix operator follows the name: "(xcor > 3)" is an
               expression */
            obj w = cur != NIL ? car(cur) : NIL;
            obj after = (w != NIL && cdr(cur) != NIL) ? car(cdr(cur)) : NIL;
            obj pw = NIL;
            if (is_word(w) && infix_index(w) < 0 && !(node_extra(w) & (WF_QUOTE | WF_COLON)) &&
                infix_index(after) < 0) {
                pw = word_proc(w);
                if (pw == NIL && !is_slot_word(w))
                    pw = proc_autoload(w);   /* (map ...) before MAP is loaded */
            }
            if (pw != NIL) {
                cur = cdr(cur);
                spush(pw);
                spush(NIL);
                spush(NIL);
                spush(mkfix(0));
                spush(PK_PCALL);
                goto call_next;
            }
            spush(PK_PAREN);
            goto expr;
        }
        if (t == w_rparen)
            err_simple("unexpected ')'");
        uint8_t f = node_extra(t);
        if (f & WF_QUOTE) {
            v = node_new(T_TCONST, node_c(t), NIL, NIL);
            goto done;
        }
        if (f & WF_COLON) {
            obj w = node_c(t);
            obj b = word_bind(w);
            if (b == NIL)
                err_dont_know(t);
            v = node_new(T_TVAR, b, w, NIL);
            goto done;
        }
        int8_t ii = infix_index(t);
        if (ii >= 0)
            err_not_enough(mkfix(infix[ii].prim));
        /* numeric words the reader kept as spelled, like 1e5 or 3.0 */
        num nv;
        if (num_of(t, &nv)) {
            v = num_make(&nv);
            goto done;
        }
        obj procref = word_proc(t);
        /* template slots ? ?1 ?2 ... and # are variables (see
           template.c), unless someone has defined a procedure by that
           name */
        if (procref == NIL && is_slot_word(t)) {
            v = node_new(T_TVAR, word_bind(t), t, NIL);
            goto done;
        }
        if (procref == NIL)
            procref = proc_autoload(t);   /* LOGOLIB/X.LG */
        if (procref == NIL)
            err_dont_know(t);
        spush(procref);
        spush(NIL);
        spush(NIL);
        spush(mkfix(0));
        spush(PK_CALL);
    }

call_next: {   /* the call frame on top: another input, or finish it */
        obj procref = sget(sp - 5);
        uint8_t n = (uint8_t)fixval(sget(sp - 2));
        uint8_t dflt, min, max;
        procref_arity(procref, &dflt, &min, &max);
        if (sget(sp - 1) == PK_PCALL) {
            if (cur != NIL && car(cur) != w_rparen) {
                if (n >= ARGS_MAX)
                    err_too_many(procref);
                goto expr;
            }
            if (cur == NIL)
                err_simple("')' missing");
            cur = cdr(cur);
            if (n < min)
                err_not_enough(procref);
            if (n > max)
                err_too_many(procref);
        } else if (n < dflt) {
            if (cur == NIL || car(cur) == w_rparen)
                err_not_enough(procref);
            goto expr;
        }
        v = mkcall(procref, sget(sp - 4), n);
        sp -= 5;
    }

done:   /* v is finished: give it to the frame on top */
    for (;;) {
        obj k = sget(sp - 1);
        if (k == PK_NEG) {
            --sp;
            v = mkcall(mkfix(P_MINUS), cons(v, NIL), 1);
            continue;
        }
        if (k == PK_PAREN) {
            --sp;
            if (cur == NIL || car(cur) != w_rparen)
                err_simple("')' missing");
            cur = cdr(cur);
            continue;
        }
        if (k == PK_RIGHT) {
            /* [minprec][left][op][PK_RIGHT]: combine, then look for
               another operator at this level */
            uint8_t op = (uint8_t)fixval(sget(sp - 2));
            v = mkcall(mkfix(infix[op].prim), cons(sget(sp - 3), cons(v, NIL)), 2);
            sp -= 3;
            spush(PK_INFIX);
            k = PK_INFIX;
        }
        if (k == PK_INFIX) {
            /* [minprec][PK_INFIX]: v is the left operand so far */
            uint8_t minprec = (uint8_t)fixval(sget(sp - 2));
            int8_t ii = cur != NIL ? infix_index(car(cur)) : -1;
            if (ii >= 0 && infix[ii].prec >= minprec) {
                cur = cdr(cur);
                if (cur == NIL)
                    err_not_enough(mkfix(infix[ii].prim));
                sset(sp - 1, v);   /* -> [minprec][left][op][PK_RIGHT] */
                spush(mkfix(ii));
                spush(PK_RIGHT);
                spush(mkfix(infix[ii].prec + 1));
                spush(PK_INFIX);
                goto operand;
            }
            sp -= 2;
            if (sp == base) {
                UNPROTECT(1);
                return v;
            }
            continue;
        }
        /* [proc][head][tail][n][PK_CALL/PK_PCALL]: v is the next input */
        obj c = cons(v, NIL);
        if (sget(sp - 4) == NIL)
            sset(sp - 4, c);
        else
            node_set_b(sget(sp - 3), c);
        sset(sp - 3, c);
        sset(sp - 2, mkfix((int16_t)(fixval(sget(sp - 2)) + 1)));
        goto call_next;
    }
}

static obj treeify(obj toks)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    PROTECT(toks);
    cur = toks;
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
