/* lforth28.c — Logo's arrays from Forth (trial, 2026-12-31: branch
   try-forth-arrays; docs/FORTH.md, "Proposal: arrays ..."). Built only
   with make LOGO_FORTH=1. In Forth's bank 28 (SYS3_BANK: bank 31 had no
   room for it), entered from lforth31.c's lf_x16_b through lforth.c's
   la_word stub; ITEMS>CELLS and CELLS>ITEMS go on to lforth30.c (bank
   30) through a stub here, in bank 28 itself: far_tramp reads a stub's
   bytes before it maps the other bank, so a stub in a bank is a call
   between banks that costs no resident RAM. */
#if defined(HAL_X16)
#pragma clang section text = ".fsys3.text" rodata = ".fsys3.rodata"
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

/* ITEMS>CELLS and CELLS>ITEMS: lforth30.c, through this stub in bank 28 */
FARV_STUB(lb_word, (uint8_t id), (id), SYS5_BANK, lb_word_b)

/* ITEM@ ( arr i -- x ), or with store ITEM! ( x arr i -- ) */
static void la_one(bool store)
{
    uint16_t i = pop();
    obj a = la_array(pop());
    uint8_t d;
    if (store) {
        obj x = la_obj((int16_t)pop());
        PROTECT(x);   /* (la_leaf may make nodes) */
        la_set(la_leaf(a, i, &d), d, x);
        UNPROTECT(1);
    } else {
        push(la_cell(la_slot(la_leaf(a, i, &d), d)));
    }
}

/* the words (lforth31.c lf_x16_b, through lforth.c's la_word); which
   one is worked out from its number (fsys.h's order), with no table.
   2ITEM@ and the rest are ITEM@ down the levels: the last indexes put
   aside, each level's array found with ITEM@, then the last ITEM@ or
   ITEM! (whose number is under the array, out of the way). */
BANKED_ENTRY void la_word_b(uint8_t id)
{
    if (id == X_ITEMSN) {
        push(array_len(la_array(pop())));
        return;
    }
    if (id >= X_TOCELLS) {
        lb_word(id);
        return;
    }
    uint8_t k = (uint8_t)(id - X_ITEMF);   /* 0 ITEM@, 1 ITEM!, 2 2ITEM@ ... */
    uint8_t more = (uint8_t)(k >> 1);      /* levels below the first */
    uint16_t later[2];
    for (uint8_t j = more; j-- > 0;)
        later[j] = pop();
    for (uint8_t j = 0; j < more; ++j) {
        la_one(false);   /* the next level's array */
        push(later[j]);
    }
    la_one(k & 1);
}
