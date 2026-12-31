/*
 * array.c — arrays and the in-place mutators (Step 5b).
 * Runs from code bank BANK_DATA2.
 *
 * An array is a T_ARRAY header (length, origin, tree height h, root)
 * over a tree of T_AVEC nodes with three handles each. A node at height
 * 0 holds three members; a node at height k > 0 holds three subtrees of
 * 3^k members each, so the root covers 3^(h+1) >= length members. To
 * find member i we walk down from the root taking digit d of i in base
 * 3 at each level; the digit comes from at most two subtractions of a
 * power of three (no division, which is slow on the 6502).
 *
 * A NIL subtree means "all members are []", the initial value, so
 * (ARRAY 1000) is a single node until members are set. A full array
 * costs about 1.5 nodes per 3 members (4 bytes per member; a list costs
 * 8), which matters with at most 32K nodes in the heap.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank6.text" rodata = ".bank6.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

#define ARRAY_MAX ((int32_t)59049)   /* 3^10: a tree of height 9 (pow3 below) */

/* 3^k members under one subtree of a node at height k */
static const uint16_t pow3[] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561, 19683};

static uint16_t arr_len(obj a) { return array_len(a); }
static int16_t arr_origin(obj a) { return fixval(node_b(a)); }

/* slot d (0, 1, 2) of a tree node */
static obj slot(obj n, uint8_t d) { return d == 0 ? node_a(n) : d == 1 ? node_b(n) : node_c(n); }
static void set_slot(obj n, uint8_t d, obj v)
{
    if (d == 0)
        node_set_a(n, v);
    else if (d == 1)
        node_set_b(n, v);
    else
        node_set_c(n, v);
}

/* digit of *i at this level, and *i reduced to the index within it */
static uint8_t digit(uint16_t *i, uint16_t p)
{
    uint8_t d = 0;
    while (*i >= p) {
        *i -= p;
        ++d;
    }
    return d;
}

obj array_new(uint16_t len, int16_t origin)
{
    if (len > ARRAY_MAX)
        err_simple(7, BSTR("Array too big"));
    uint8_t h = 0;
    while ((uint32_t)pow3[h] * 3 < len)
        ++h;
    obj a = node_new_data(T_ARRAY, len, mkfix(origin));   /* c = NIL */
    node_set_extra(a, h);
    return a;
}

#if defined(LOGO_FORTH)
/* FORTHARRAY's arrays (obj.h AF_CELLS): member i is the cell at
   $A000 + (c & $7FFF) + 2i of Forth's data space (fcore.c's resident
   d_peek and d_poke map its banks) */
uint8_t d_peek(uint16_t a);
void d_poke(uint16_t a, uint8_t v);
static uint16_t cell_at(obj a, uint16_t i)
{
    return (uint16_t)(0xA000u + (node_c(a) & 0x7FFFu) + 2u * i);
}
#endif

/* member i (0-based, i < length) */
BANKED_ENTRY obj array_item_impl(obj a, uint16_t i)
{
#if defined(LOGO_FORTH)
    if (node_extra(a) & AF_CELLS) {
        uint16_t at = cell_at(a, i);
        int16_t v = (int16_t)(d_peek(at) | (uint16_t)d_peek((uint16_t)(at + 1)) << 8);
        if (v >= FIX_MIN && v <= FIX_MAX)
            return mkfix(v);
        return node_new_data(T_INT, (uint16_t)v, v < 0 ? 0xFFFFu : 0);
    }
#endif
    uint8_t h = node_extra(a);
    obj n = node_c(a);
    for (;;) {
        if (n == NIL)
            return NIL;
        n = slot(n, digit(&i, pow3[h]));
        if (h-- == 0)
            return n;
    }
}

/* set member i (0-based, i < length), making tree nodes as needed */
static void array_set(obj a, uint16_t i, obj v)
{
#if defined(LOGO_FORTH)
    if (node_extra(a) & AF_CELLS) {   /* a whole number from -32768 to 32767 only */
        uint16_t c;
        if (IS_FIX(v))
            c = (uint16_t)fixval(v);
        else if (is_tag(v, T_INT) && node_b(v) == (node_a(v) & 0x8000u ? 0xFFFFu : 0))
            c = node_a(v);
        else
            err_bad_input(v);
        uint16_t at = cell_at(a, i);
        d_poke(at, (uint8_t)c);
        d_poke((uint16_t)(at + 1), (uint8_t)(c >> 8));
        return;
    }
#endif
    PROTECT(a);
    PROTECT(v);
    uint8_t h = node_extra(a);
    obj parent = a;   /* the root hangs off the header's c field */
    uint8_t d = 2;
    for (;;) {
        obj n = slot(parent, d);
        if (n == NIL) {
            if (v == NIL)
                break;   /* already [] */
            n = node_new(T_AVEC, NIL, NIL, NIL);   /* parent is reachable from a */
            set_slot(parent, d, n);
        }
        d = digit(&i, pow3[h]);
        if (h-- == 0) {
            set_slot(n, d, v);
            break;
        }
        parent = n;
    }
    UNPROTECT(2);
}

BANKED_ENTRY obj list_to_array_impl(obj list, int16_t origin)
{
    PROTECT(list);
    obj a = array_new(list_length(list), origin);
    PROTECT(a);
    for (uint16_t i = 0; list != NIL; list = cdr(list), ++i)
        array_set(a, i, car(list));
    UNPROTECT(2);
    return a;
}

/* ---- inputs ---------------------------------------------------------- */

static obj arg_array(uint8_t k)
{
    if (!is_array(pargs[k]))
        err_bad_input(pargs[k]);
    return pargs[k];
}

/* optional origin input k (default 1) */
static int16_t arg_origin(uint8_t k)
{
    if (pargc <= k)
        return 1;
    int32_t o = arg_int(k);
    if (o < FIX_MIN || o > FIX_MAX)
        err_bad_input(pargs[k]);
    return (int16_t)o;
}

/* the index input (Logo numbering, from the origin) as 0-based; ix is
   the input reported in the error message */
static uint16_t array_index(obj a, int32_t i, obj ix)
{
    int32_t off = i - arr_origin(a);
    if (off < 0 || off >= arr_len(a))
        err_bad_input(ix);
    return (uint16_t)off;
}

/* ---- ARRAY, MDARRAY, LISTTOARRAY, ARRAYTOLIST, ARRAYP ----------------- */

obj p_array(void)
{
    int32_t n = arg_int(0);
    if (n < 0 || n > ARRAY_MAX)
        err_bad_input(pargs[0]);
    return array_new((uint16_t)n, arg_origin(1));
}

/* an array for the sizes in dims, each member an array for the rest */
static obj mdarray(obj dims, int16_t origin, uint8_t depth)
{
    if (depth > 20)
        err_simple(7, BSTR("Too many dimensions"));
    num v;
    int32_t n;
    if (!num_of(car(dims), &v) || !num_to_int(&v, &n) || n < 0 || n > ARRAY_MAX)
        err_bad_input(car(dims));
    obj a = array_new((uint16_t)n, origin);
    if (cdr(dims) != NIL) {
        PROTECT(a);
        for (uint16_t i = 0; i < (uint16_t)n; ++i)
            array_set(a, i, mdarray(cdr(dims), origin, (uint8_t)(depth + 1)));
        UNPROTECT(1);
    }
    return a;
}

obj p_mdarray(void)
{
    obj dims = arg_list(0);
    if (dims == NIL)
        err_bad_input(dims);
    return mdarray(dims, arg_origin(1), 0);
}

obj p_listtoarray(void) { return list_to_array_impl(arg_list(0), arg_origin(1)); }

/* an array's members as a new list (ARRAYTOLIST; FOREACH on an array,
   loops.c, through far.c array_to_list) */
BANKED_ENTRY obj array_to_list_impl(obj a)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (uint16_t i = 0, n = arr_len(a); i < n; ++i)
        lb_add(&lb, array_item_impl(a, i));
    UNPROTECT(1);
    return lb.head;
}

obj p_arraytolist(void) { return array_to_list_impl(arg_array(0)); }

/* "{": the evaluator's copy of an array literal (see parse.c) */
obj p_arraylit(void)
{
    obj a = pargs[0];
    obj c = array_new(arr_len(a), arr_origin(a));
    PROTECT(c);
    for (uint16_t i = 0, n = arr_len(a); i < n; ++i)
        array_set(c, i, array_item_impl(a, i));
    UNPROTECT(1);
    return c;
}

obj p_arrayp(void) { return truth_obj(is_array(pargs[0])); }

/* ---- ITEM, SETITEM, MDITEM, MDSETITEM -------------------------------- */

obj p_item(void)
{
    int32_t i = arg_int(0);
    obj x = pargs[1];
    if (is_array(x))
        return array_item_impl(x, array_index(x, i, pargs[0]));
    if (i < 1)
        err_bad_input(pargs[0]);
    if (is_list(x)) {
        for (; x != NIL && i > 1; --i)
            x = cdr(x);
        if (x == NIL)
            err_bad_value(pargs[0]);
        return car(x);
    }
    uint8_t n = arg_text(1, txt_a);
    if (i > n)
        err_bad_value(pargs[0]);
    return word_from_text(txt_a + i - 1, 1);
}

/* does x contain the array a (so storing x in a would make a loop)? */
/* Not recursive (see EQUALP in logic.c): values still to look at are
   kept on the evaluator's stack above its top. .SETBF can make a list
   circular, so after CONTAINS_STEPS values give up and say yes (refuse
   the SETITEM rather than loop). */
#define CONTAINS_STEPS 20000u
static bool contains(obj x, obj a)
{
    uint16_t base = sp, steps = 0;
    for (;;) {
        if (x == a || ++steps > CONTAINS_STEPS)
            goto yes;
        if (is_cons(x)) {
            spush(cdr(x));   /* the rest of the list, after the first */
            x = car(x);
            continue;
        }
        if (is_array(x))
            for (uint16_t i = 0, n = arr_len(x); i < n; ++i)
                spush(array_item_impl(x, i));
        if (sp == base)
            return false;
        x = spop();
    }
yes:
    sp = base;
    return true;
}

static obj setitem(bool check)
{
    obj a = arg_array(1);
    uint16_t i = array_index(a, arg_int(0), pargs[0]);
    if (check && contains(pargs[2], a))
        err_bad_input(pargs[2]);
    array_set(a, i, pargs[2]);
    return NOVALUE;
}

obj p_setitem(void) { return setitem(true); }
obj p_dotsetitem(void) { return setitem(false); }

/* follow all but the last index of the list ix down nested arrays;
   *last = the last index */
static obj md_walk(obj a, obj ix, obj *last)
{
    if (ix == NIL)
        err_bad_input(ix);
    for (; cdr(ix) != NIL; ix = cdr(ix)) {
        if (!is_array(a))
            err_bad_input(a);
        num v;
        int32_t i;
        if (!num_of(car(ix), &v) || !num_to_int(&v, &i))
            err_bad_input(car(ix));
        a = array_item_impl(a, array_index(a, i, car(ix)));
    }
    if (!is_array(a))
        err_bad_input(a);
    *last = car(ix);
    return a;
}

static uint16_t md_last(obj a, obj ix)
{
    num v;
    int32_t i;
    if (!num_of(ix, &v) || !num_to_int(&v, &i))
        err_bad_input(ix);
    return array_index(a, i, ix);
}

obj p_mditem(void)
{
    if (arg_list(0) == NIL)
        return pargs[1];   /* no indexes: the array itself (as UCBLogo) */
    obj ix;
    obj a = md_walk(pargs[1], pargs[0], &ix);
    return array_item_impl(a, md_last(a, ix));
}

obj p_mdsetitem(void)
{
    obj ix;
    obj a = md_walk(pargs[1], arg_list(0), &ix);
    uint16_t i = md_last(a, ix);
    if (contains(pargs[2], pargs[1]) || contains(pargs[2], a))
        err_bad_input(pargs[2]);
    array_set(a, i, pargs[2]);
    return NOVALUE;
}

/* ---- identity and list mutators -------------------------------------- */

/* .EQ: the same object, so changing one with a mutator changes the other */
obj p_doteq(void) { return truth_obj(pargs[0] == pargs[1]); }

/* .SETFIRST and .SETBF change a list in place: the evaluator's cache of
   parsed lists (RUN, IF, REPEAT, loop bodies: eval.c) forgets them all,
   so a changed list runs as it now is. (UCBLogo runs the old one.) */
obj p_dotsetfirst(void)
{
    if (!is_cons(pargs[0]))
        err_bad_input(pargs[0]);
    node_set_a(pargs[0], pargs[1]);
    eval_gc_before();
    return NOVALUE;
}

obj p_dotsetbf(void)
{
    if (!is_cons(pargs[0]))
        err_bad_input(pargs[0]);
    node_set_b(pargs[0], arg_list(1));
    eval_gc_before();
    return NOVALUE;
}
