/* sys3.c — the Forth prototype's third system bank: the words written
   in C that don't compile code or parse (output, data space, BASE,
   WORDS, ...), numbered from S3_FIRST. Compiled code reaches them
   through f_sys, the interpreter through main.c's sys3_far. New words
   that only work on the stacks and memory belong here. */
#pragma clang section text = ".bank3.text" rodata = ".bank3.rodata"

#include <cbm.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"

static void emit(char c) { cbm_k_chrout((uint8_t)c); }

static void type(uint16_t a, uint16_t n)
{
    for (; n; n--)
        emit((char)d_peek(a++));
}

/* >BODY: the data address a CREATE word pushes, read back from its
   code, which starts with sys.c's c_lit: dex dex lda #lo sta 0,x, then
   stz 1,x (high byte 0), sta 1,x (high = low) or lda #hi sta 1,x */
static uint16_t to_body(uint16_t xt)
{
    uint8_t b = DICT0 + (uint8_t)(xt >> 13), lo, op;
    uint16_t a = (xt & 0x1FFF) | 0xA000;
    if (cb_peek(b, a) != 0xCA || cb_peek(b, a + 1) != 0xCA || cb_peek(b, a + 2) != 0xA9)
        f_abort(ERR_NOTCREATE);
    lo = cb_peek(b, a + 3);
    op = cb_peek(b, a + 6);
    if (op == 0x74) /* stz 1,x */
        return lo;
    if (op == 0x95) /* sta 1,x */
        return lo | (uint16_t)lo << 8;
    return lo | (uint16_t)cb_peek(b, a + 7) << 8; /* lda #hi */
}

/* (does), from r_does: CREATE's newest word now pushes its data address
   and goes on to the DOES> part (xt d): its rts becomes jmp d in the same
   code bank, else jsr r_farcall / bank / address / rts (CREATE left the
   room). It is called from now on, no longer compiled as its literal. */
static void do_does(uint16_t d)
{
    uint8_t b = DICT0 + cr_idx, db = DICT0 + (uint8_t)(d >> 13);
    uint16_t at = cr_rts, a = (d & 0x1FFF) | 0xA000;
    if (cr_word == NO_WORD || cr_word != nwords - 1)
        f_abort(ERR_NOTCREATE);
    if (db == b) {
        cb_poke(b, at++, 0x4C); /* jmp */
    } else {
        cb_poke(b, at++, 0x20); /* jsr r_farcall */
        cb_poke(b, at++, (uint8_t)(uintptr_t)r_farcall);
        cb_poke(b, at++, (uint8_t)((uintptr_t)r_farcall >> 8));
        cb_poke(b, at++, db);
    }
    cb_poke(b, at++, (uint8_t)a);
    cb_poke(b, at++, (uint8_t)(a >> 8));
    cb_poke(b, at, 0x60); /* rts (after the far call; spare after jmp) */
    hdr_flags(cr_word, 0, F_LIT);
}

BANKED_ENTRY void sys_dispatch3(uint8_t id)
{
    uint16_t v;
    switch (id) {
    case S_DOT:
        print_n_far((int16_t)pop());
        break;
    case S_UDOT:
        print_u_far(pop());
        break;
    case S_DDOT:
        v = pop();
        print_n_far((int32_t)((uint32_t)v << 16 | pop()));
        break;
    case S_DOTS: {
        uint8_t x;
        emit('<');
        print_u_far((DSP0 - f_dsp) / 2);
        emit('>');
        emit(' ');
        for (x = DSP0 - 2; x >= f_dsp && x < DSP0; x -= 2)
            print_n_far(*(int16_t *)(uintptr_t)x);
        break;
    }
    case S_CR:
        emit('\r');
        break;
    case S_SPACE:
        emit(' ');
        break;
    case S_SPACES:
        for (v = pop(); (int16_t)v > 0; v--)
            emit(' ');
        break;
    case S_TYPE:
        v = pop();
        type(pop(), v);
        break;
    case S_ALLOT:
        data_take(pop());
        break;
    case S_COMMA:
        v = pop();
        {
            uint16_t a = data_take(2);
            d_poke(a, (uint8_t)v);
            d_poke(a + 1, (uint8_t)(v >> 8));
        }
        break;
    case S_CCOMMA:
        d_poke(data_take(1), (uint8_t)pop());
        break;
    case S_HERE:
        push(dp);
        break;
    case S_IMMEDIATE:
        hdr_flags(nwords - 1, F_IMM, 0);
        break;
    case S_DECIMAL:
        d_poke(base_addr, 10);
        break;
    case S_HEX:
        d_poke(base_addr, 16);
        break;
    case S_WORDS:
        words_far();
        break;
    case S_BYE:
        bye_flag = 1;
        tin = tlen;
        break;
    case S_DOES_RT:
        do_does(pop());
        break;
    case S_THROW: /* -1 is ABORT; anything else but 0 is caught as itself */
        v = pop();
        if (v == 0xFFFF)
            f_abort(ERR_ABORT);
        if (v) {
            f_throw = v;
            f_abort(ERR_THROW);
        }
        break;
    case S_TOBODY:
        push(to_body(pop()));
        break;
    case S_DEPTH:
        push((DSP0 - f_dsp) / 2);
        break;
    case S_ABORT:
        f_abort(ERR_ABORT);
    }
}
