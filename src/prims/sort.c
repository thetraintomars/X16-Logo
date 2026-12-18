/*
 * sort.c — SORT list   (SORT list test)   an X16 Logo addition: UCBLogo
 * has no SORT. Code bank BANK_SORT (18), through sort_step (far.c) from
 * loops.c, which runs SORT as a loop on the evaluator's stack, so a test
 * template can be called between the steps of the merge.
 *
 *   sort [banana 42 [x y] apple 7 []]          -> [7 42 apple banana [] [x y]]
 *   (sort [10 9 100 -3] [[a b] :a > :b])       -> [100 10 9 -3]
 *
 * Without a test the order is ORDER's in examples/sort.lg (the same sort
 * written in Logo): numbers first, by value; then words, alphabetically
 * (BEFOREP: case ignored); then lists, then arrays, those two member by
 * member, a shorter one first when it starts the longer. With a test,
 * (test x y) says whether x goes before y. Stable: equal members keep
 * their order.
 *
 * A bottom-up merge sort: the members, copied, start as runs of one, in
 * a queue; the first two runs are merged (relinking our own copy, so
 * nothing is allocated while merging) and the result goes to the back,
 * until one run is left. Frame fields (loops.c's numbering):
 *   F1 the test (NIL: ORDER, in C), F2 the queue's first cell, F3 its
 *   last, F4 run a's rest, F5 run b's rest, F6 the merged run's first
 *   member, F0 its last (F4-F6 and F0 only while the test runs), F7 the
 *   queue cell for the merged run (NIL: no merge under way; F2 and F7
 *   both NIL: not started). F6 is the result at the end.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank18.text" rodata = ".bank18.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

#define FIELD(i) ((uint16_t)(sp - 1 - (i)))
#define F1 2
#define F2 3
#define F3 4
#define F4 5
#define F5 6
#define F6 7
#define F0 8
#define F7 9

static obj get(uint8_t i) { return sget(FIELD(i)); }
static void put(uint8_t i, obj v) { sset(FIELD(i), v); }

/* numbers 1, words 2, lists 3, anything else (arrays) 4 */
static uint8_t rank(obj x, num *n)
{
    if (is_list(x))
        return 3;
    if (num_of(x, n))
        return 1;
    return is_wordlike(x) ? 2 : 4;
}

/* ORDER: <0 if a goes before b, 0 if neither, >0 if b before a */
static int8_t order(obj a, obj b, uint8_t depth)
{
    num na, nb;
    uint8_t ra = rank(a, &na), rb = rank(b, &nb);
    if (ra != rb)
        return ra < rb ? -1 : 1;
    if (ra == 1)
        return num_cmp(&na, &nb);
    if (ra == 2) {
        uint8_t n = obj_text(a, txt_a), m = obj_text(b, txt_b);
        for (uint8_t k = 0; k < n && k < m; ++k) {
            char x = txt_a[k], y = txt_b[k];
            if (x >= 'A' && x <= 'Z')
                x = (char)(x + 32);
            if (y >= 'A' && y <= 'Z')
                y = (char)(y + 32);
            if (x != y)
                return x < y ? -1 : 1;
        }
        return n < m ? -1 : n > m;
    }
    if (++depth > 12)   /* the 6502's stack is small */
        err_bad_input(a);
    if (ra == 3) {
        for (; a != NIL && b != NIL; a = cdr(a), b = cdr(b)) {
            int8_t c = order(car(a), car(b), depth);
            if (c)
                return c;
        }
        return a == NIL ? (b == NIL ? 0 : -1) : 1;
    }
    if (!is_array(a) || !is_array(b))
        return 0;
    uint16_t n = array_len(a), m = array_len(b);
    for (uint16_t i = 0; i < n && i < m; ++i) {
        int8_t c = order(array_item(a, i), array_item(b, i), depth);
        if (c)
            return c;
    }
    return n < m ? -1 : n > m;
}

/* The merge's state, in C variables while merging (nothing is allocated
   then, so the GC can't run); in the frame while the test runs. */
#if defined(HAL_X16)   /* in this bank, not resident RAM */
#define BANKDATA __attribute__((section(".bank18.data")))
#else
#define BANKDATA
#endif
static BANKDATA obj run_a, run_b, head, tail;

/* member x (run a's or b's first) onto the merged run; outputs the rest */
static obj take(obj x)
{
    if (tail == NIL)
        head = x;
    else
        node_set_b(tail, x);
    tail = x;
    return cdr(x);
}

/* Set up (first call), or go on after the test template gave v. Says
   what loops.c does next: LA_DONE (the result in F6) or LA_CALL (the
   test, on pargs). */
BANKED_ENTRY uint8_t sort_step_impl(obj v)
{
    if (get(F2) == NIL && get(F7) == NIL) {   /* starting */
        obj l = pargs[0];
        if (!is_list(l))
            err_bad_input(l);
        if (pargc > 1)
            put(F1, pargs[1]);
        /* a run of one per member, each in a queue cell */
        lbuild q;
        lb_init(&q);
        PROTECT(q.head);
        for (; l != NIL; l = cdr(l))
            lb_add(&q, cons(car(l), NIL));
        UNPROTECT(1);
        if (q.head == NIL || cdr(q.head) == NIL) {
            put(F6, q.head == NIL ? NIL : car(q.head));
            return LA_DONE;
        }
        put(F2, q.head);
        put(F3, q.tail);
    } else {
        /* the test's answer: does b's first go before a's? */
        run_a = get(F4);
        run_b = get(F5);
        head = get(F6);
        tail = get(F0);
        obj c = v != NOVALUE && is_word(v) ? word_canon(v) : NIL;
        if (c != w_true && c != w_false)
            err_bad_input(v == NOVALUE ? get(F1) : v);
        if (c == w_true)
            run_b = take(run_b);
        else
            run_a = take(run_a);
        goto merge;
    }
    for (;;) {
        /* the next two runs from the front of the queue */
        obj q = get(F2);
        if (cdr(q) == NIL) {
            put(F6, car(q));   /* one run left: sorted */
            return LA_DONE;
        }
        put(F7, q);   /* its cell will hold the merged run */
        run_a = car(q);
        q = cdr(q);
        run_b = car(q);
        q = cdr(q);
        put(F2, q);
        if (q == NIL)
            put(F3, NIL);
        head = tail = NIL;
    merge:
        if (get(F1) != NIL) {
            if (run_a != NIL && run_b != NIL) {   /* ask the test */
                put(F4, run_a);
                put(F5, run_b);
                put(F6, head);
                put(F0, tail);
                pargs[0] = car(run_b);
                pargs[1] = car(run_a);
                pargc = 2;
                return LA_CALL;
            }
        } else {
            while (run_a != NIL && run_b != NIL) {
                if (order(car(run_b), car(run_a), 0) < 0)
                    run_b = take(run_b);
                else
                    run_a = take(run_a);
            }
        }
        /* one run used up: the other's rest ends the merged run */
        take(run_a != NIL ? run_a : run_b);
        obj cell = get(F7);
        node_set_a(cell, head);
        node_set_b(cell, NIL);
        obj last = get(F3);
        if (last == NIL)
            put(F2, cell);
        else
            node_set_b(last, cell);
        put(F3, cell);
        put(F7, NIL);
    }
}
