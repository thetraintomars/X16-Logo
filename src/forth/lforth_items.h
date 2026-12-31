/* lforth_items.h — the parts of Logo's arrays' words (trial) that both
   lforth28.c (bank 28: ITEM@ and the rest) and lforth30.c (bank 30:
   ITEMS>CELLS, CELLS>ITEMS) use: static, so each bank has its own copy
   (code in one bank can't call another's but through a stub). Included
   once by each, after forth.h, fsys.h and heap.h. Built only with make
   LOGO_FORTH=1.

   A Logo array given to a Forth word arrives as one cell, its handle
   (lforth31.c lf_run). ITEM@ ( arr i -- x ), ITEM! ( x arr i -- ),
   ITEMS ( arr -- n ), 2ITEM@ ( arr i j -- x ), 2ITEM! ( x arr i j -- ),
   3ITEM@ ( arr i j k -- x ), 3ITEM! ( x arr i j k -- ) read and write
   it where it is, so Logo sees every change: by reference. Indexes
   count from 0, whatever the array's origin (Tim). A member must be a
   whole number from -32768 to 32767, or an array (MDARRAY's arrays of
   arrays: ITEM@ gives its handle, so ITEM@ chains to any depth; 2ITEM@
   and 3ITEM@ do two and three levels in one call). ITEMS>CELLS ( arr
   addr -- ) and CELLS>ITEMS ( addr arr -- ) copy every member at once,
   an array of arrays row after row, to or from cells in data space
   (lforth30.c).

   The arrays given are pargs, so the collector keeps them while the
   word runs; a handle kept in a Forth variable for later may be stale,
   so every one is checked: a node in one of the heap's banks, tagged
   T_ARRAY. The tree is prims/array.c's (obj.h T_ARRAY, T_AVEC: three
   members a node, 3^h under each slot at height h), walked here through
   heap.h's node functions: bank 6 has no room for entries into it.

   Written small, and with no static variables (they would be resident
   .bss), no switch, no table (with link-time optimisation a switch's
   jump table goes into resident .rodata, and a table equal to array.c's
   pow3 was merged with it into this bank, breaking Logo's own arrays),
   and not number.c's num_of or num_from_i32 (brought in, 2 KB). */


#ifndef LFORTH_ITEMS_H
#define LFORTH_ITEMS_H

extern uint8_t heap_banks[32]; /* core/heap.c: 0 past the heap's end */

/* slot d (0-2) of node n: one copy each, not inlined */
__attribute__((noinline)) static obj la_slot(obj n, uint8_t d)
{
    return d == 0 ? node_a(n) : d == 1 ? node_b(n) : node_c(n);
}

__attribute__((noinline)) static void la_set(obj n, uint8_t d, obj v)
{
    if (d == 0)
        node_set_a(n, v);
    else if (d == 1)
        node_set_b(n, v);
    else
        node_set_c(n, v);
}

/* slot d of n, made (an empty tree node) if there is none */
static obj la_node(obj n, uint8_t d)
{
    obj c = la_slot(n, d);
    if (c == NIL) {
        c = node_new(T_AVEC, NIL, NIL, NIL);   /* reachable through n */
        la_set(n, d, c);
    }
    return c;
}

static uint16_t la_pow3(uint8_t h)
{
    uint16_t p = 1;
    while (h--)
        p *= 3;
    return p;
}

__attribute__((noinline)) static obj la_array(uint16_t a)
{
    obj o = (obj)a;
    if (!is_node(o) || heap_banks[(uint8_t)(o >> 10)] == 0 || !is_array(o) ||
        (node_extra(o) & AF_CELLS))   /* a FORTHARRAY: its cells are @ and !'s */
        f_abort(ERR_NOTARRAY);
    return o;
}

/* a member as a cell: a small number in the handle, a T_INT node (low
   16 bits in a, high in b) within a cell, or an array (its handle);
   anything else (a decimal, even 3.0, a word, a list, []) an error */
__attribute__((noinline)) static uint16_t la_cell(obj m)
{
    if (IS_FIX(m))
        return (uint16_t)fixval(m);
    if (is_array(m))
        return m;
    if (is_tag(m, T_INT)) {
        uint16_t lo = node_a(m);
        if (node_b(m) == (lo & 0x8000u ? 0xFFFFu : 0))
            return lo;
    }
    f_abort(ERR_ITEM);
}

/* a cell as a Logo number */
__attribute__((noinline)) static obj la_obj(int16_t v)
{
    if (v >= FIX_MIN && v <= FIX_MAX)
        return mkfix(v);
    return node_new_data(T_INT, (uint16_t)v, v < 0 ? 0xFFFFu : 0);
}

/* member i (0-based) of a: the leaf node holding it (made as needed),
   its slot in *d */
__attribute__((unused)) static obj la_leaf(obj a, uint16_t i, uint8_t *d)
{
    if (i >= array_len(a))
        f_abort(ERR_ITEM);
    uint8_t h = node_extra(a);
    obj n = la_node(a, 2);   /* the root hangs off the header's c */
    for (;;) {
        uint16_t p = la_pow3(h);
        uint8_t k = 0;
        while (i >= p) {
            i -= p;
            ++k;
        }
        if (h-- == 0) {
            *d = k;
            return n;
        }
        n = la_node(n, k);
    }
}

#endif
