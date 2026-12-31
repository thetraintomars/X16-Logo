/* lforth28.c — Logo's arrays from Forth (trial, 2026-12-31: branch
   try-forth-arrays; docs/FORTH.md, "Proposal: arrays ..."). Built only
   with make LOGO_FORTH=1. In Forth's bank 28 (SYS3_BANK: bank 31 had no
   room for it), entered from lf_x16_b, the X16 words' way in (at the
   end: lforth.c's forth_x16_word stub); ITEMS>CELLS and CELLS>ITEMS go on to lforth30.c (bank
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
#include "console.h"
#include "gfx.h"

uint8_t gfx_read_far(int16_t x, int16_t y);   /* core/far.c */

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

/* the words (lf_x16_b, below); which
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

/* the X16 words, the usual way (lforth.c forth_x16_word; here, beside
   the arrays' words, since bank 31 had no room): as Logo's
   SETPIXEL (prims/draw.c: a text-only screen splits to show the
   drawing; PENREVERSE is the turtle's, so the pixel is set, not XOR'd)
   and PIXEL (but 0 off the screen, as FORTH.PRG's) */
BANKED_ENTRY void lf_x16_b(uint8_t id)
{
    if (id >= XL_FIRST) {   /* (not in the switch: its jump table would be resident) */
        la_word_b(id);   /* Logo's arrays' words (trial), above */
        return;
    }
    switch (id) {
    case X_SETPIXEL: {
        uint16_t c = pop();
        int16_t y = (int16_t)pop(), x = (int16_t)pop();
        if (c > 255)
            f_abort(ERR_RANGE);
        if (screen_get() == SCREEN_TEXT)
            screen_set(SCREEN_SPLIT);
        gfx_line(x, y, x, y, (uint8_t)c);
        break;
    }
    case X_PIXEL: {
        int16_t y = (int16_t)pop(), x = (int16_t)pop();
        push(gfx_read_far(x, y));
        break;
    }
    default:
        f_abort(ERR_UNDEF);
    }
}
