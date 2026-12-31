/* lforth30.c — Logo's arrays from Forth, whole (trial, 2026-12-31:
   branch try-forth-arrays): ITEMS>CELLS ( arr addr -- ) and CELLS>ITEMS
   ( addr arr -- ). Built only with make LOGO_FORTH=1. In Forth's bank 30
   (SYS5_BANK), entered from lforth28.c's la_word_b through its lb_word
   stub; the helpers are lforth_items.h's (this bank's own copies). */
#if defined(HAL_X16)
#pragma clang section text = ".fsys5.text" rodata = ".fsys5.rodata"
#endif
#define FORTH_IN_LOGO 1
#include <stdbool.h>
#include <stdint.h>

#include "core/bank.h" /* (before forth.h: it includes x16-kit/banks after its BANK_GET) */
#include "core/error.h"
#include "core/heap.h"
#include "core/obj.h"
#include "forth.h"
#undef fm_chosen /* (hal.h's macro; fsys.h's variable: see lforth.c) */
#include "fsys.h"
#include "lforth.h"
#include "lforth_items.h"

/* ITEMS>CELLS and CELLS>ITEMS: where the next cell is, and which way */
struct lb_state {
    uint16_t at;
    bool in;   /* CELLS>ITEMS: to the array */
};

static void lb_array(obj a, struct lb_state *st);

/* the subtree in slot d of parent, of height h, holding left members,
   walked once in order (a leaf's three members together): finding each
   member from the top took 0.42 ms a member */
static void lb_tree(obj parent, uint8_t d, uint8_t h, uint16_t left, struct lb_state *st)
{
    obj n = la_slot(parent, d);
    if (n == NIL) {
        if (!st->in)
            f_abort(ERR_ITEM);   /* [] members */
        n = la_node(parent, d);
    }
    uint16_t p = la_pow3(h);
    for (uint8_t k = 0; k < 3 && left; ++k) {
        if (h) {
            uint16_t sub = left < p ? left : p;
            left -= sub;
            lb_tree(n, k, (uint8_t)(h - 1), sub, st);
            continue;
        }
        --left;
        obj m = la_slot(n, k);
        if (is_array(m)) {
            lb_array(m, st);
        } else if (st->in) {
            la_set(n, k, la_obj((int16_t)d_peek16(st->at)));   /* (n is reachable) */
            st->at += 2;
        } else {
            uint16_t c = la_cell(m);
            d_poke(st->at, (uint8_t)c);
            d_poke((uint16_t)(st->at + 1), (uint8_t)(c >> 8));
            st->at += 2;
        }
    }
}

static void lb_array(obj a, struct lb_state *st)
{
    if (node_extra(a) & AF_CELLS)   /* a FORTHARRAY member: not a tree */
        f_abort(ERR_NOTARRAY);
    if (array_len(a))
        lb_tree(a, 2, node_extra(a), array_len(a), st);   /* the root: the header's c */
}

/* ITEMS>CELLS ( arr addr -- ), CELLS>ITEMS ( addr arr -- ) */
BANKED_ENTRY void lb_word_b(uint8_t id)
{
    struct lb_state st;
    st.in = id == X_TOITEMS;
    uint16_t x = pop(), y = pop();
    st.at = st.in ? y : x;
    lb_array(la_array(st.in ? x : y), &st);
}
