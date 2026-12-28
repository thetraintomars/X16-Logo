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

/* ---- pictured numbers: <# # #S #> HOLD HOLDS SIGN, and . U. D. .R U.R .S
   The digits are made right to left, from hold_buf's end down to hld.
   Forth 2012 asks for room for at least 2 * 16 + 2 characters. */
#define HOLD_MAX 40
static char hold_buf[HOLD_MAX];
static uint8_t hld = HOLD_MAX;

static void hold(char c)
{
    if (!hld)
        f_abort(ERR_PICTURE);
    hold_buf[--hld] = c;
}

/* ud's last digit in BASE into the picture; returns ud / BASE. Short
   division a byte at a time, as BASE fits a byte: 32-bit / and % would
   each link a library routine of about 340 resident bytes. */
static uint32_t digit(uint32_t u)
{
    uint8_t b = (uint8_t)d_peek(base_addr), k;
    uint8_t *p = (uint8_t *)&u; /* little-endian: p[3] is the top byte */
    uint16_t r = 0;
    if (b < 2 || b > 36)
        b = 10;
    for (k = 4; k--;) {
        r = r << 8 | p[k];
        p[k] = (uint8_t)(r / b);
        r %= b;
    }
    hold((char)(r < 10 ? '0' + r : 'A' - 10 + r));
    return u;
}

/* a double: high cell on top */
static uint32_t pop_ud(void)
{
    uint16_t hi = pop();
    return (uint32_t)hi << 16 | pop();
}

static void push_ud(uint32_t u)
{
    push((uint16_t)u);
    push((uint16_t)(u >> 16));
}

/* u (with a - if neg), right-aligned in w columns, then a space if sp */
static void show(uint32_t u, uint8_t neg, uint8_t w, uint8_t sp)
{
    uint8_t k;
    hld = HOLD_MAX;
    do
        u = digit(u);
    while (u);
    if (neg)
        hold('-');
    for (k = HOLD_MAX - hld; k < w; k++)
        emit(' ');
    for (k = hld; k < HOLD_MAX; k++)
        emit(hold_buf[k]);
    if (sp)
        emit(' ');
}

/* a signed number, as show */
static void show_n(int32_t v, uint8_t w, uint8_t sp)
{
    if (v < 0)
        show((uint32_t)-v, 1, w, sp);
    else
        show((uint32_t)v, 0, w, sp);
}

/* DEFER! ( xt2 xt1 -- ): DEFER word xt1 now runs xt2: its first 7 bytes
   become jmp xt2 (the same code bank, or the kernel, in every bank) or
   jsr r_farcall / bank / address / rts, and bytes 7-8 keep xt2 for
   DEFER@. */
static void defer_store(uint16_t d, uint16_t t)
{
    uint8_t b = DICT0 + (uint8_t)(d >> 13), tb = DICT0 + (uint8_t)(t >> 13);
    uint16_t at = (d & 0x1FFF) | 0xA000, ta = (t & 0x1FFF) | 0xA000;
    if (tb == b || ta < kernel_top) {
        cb_poke(b, at, 0x4C); /* jmp */
    } else {
        cb_poke(b, at, 0x20); /* jsr r_farcall */
        cb_poke(b, at + 1, (uint8_t)(uintptr_t)r_farcall);
        cb_poke(b, at + 2, (uint8_t)((uintptr_t)r_farcall >> 8));
        cb_poke(b, at + 3, tb);
        at += 3;
    }
    cb_poke(b, at + 1, (uint8_t)ta);
    cb_poke(b, at + 2, (uint8_t)(ta >> 8));
    cb_poke(b, at + 3, 0x60); /* rts (after the far call) */
    at = (d & 0x1FFF) | 0xA000;
    cb_poke(b, at + 7, (uint8_t)t);
    cb_poke(b, at + 8, (uint8_t)(t >> 8));
}

BANKED_ENTRY void sys_dispatch3(uint8_t id)
{
    uint16_t v;
    switch (id) {
    case S_DOT:
        show_n((int16_t)pop(), 0, 1);
        break;
    case S_UDOT:
        show(pop(), 0, 0, 1);
        break;
    case S_DDOT:
        show_n((int32_t)pop_ud(), 0, 1);
        break;
    case S_DOTR:
    case S_UDOTR:
        v = pop(); /* the width */
        if (id == S_DOTR)
            show_n((int16_t)pop(), (uint8_t)v, 0);
        else
            show(pop(), 0, (uint8_t)v, 0);
        break;
    case S_DOTS: { /* <depth> then the cells, deepest first */
        uint8_t x;
        emit('<');
        show((DSP0 - f_dsp) / 2, 0, 0, 0);
        emit('>');
        emit(' ');
        for (x = DSP0 - 2; x >= f_dsp && x < DSP0; x -= 2)
            show_n(*(int16_t *)(uintptr_t)x, 0, 1);
        break;
    }
    case S_ABORTQ_RT: { /* ( flag addr u ): a true flag stops, with the message */
        uint16_t u = pop(), a = pop();
        if (pop()) {
            abortq_a = a;
            abortq_n = u;
            f_abort(ERR_ABORTQ);
        }
        break;
    }
    case S_DEFERSTORE:
        v = pop();
        defer_store(v, pop());
        break;
    case S_DEFERFETCH: { /* ( xt1 -- xt2 ) */
        uint8_t b;
        v = pop();
        b = DICT0 + (uint8_t)(v >> 13);
        v = (v & 0x1FFF) | 0xA000;
        push(cb_peek(b, v + 7) | (uint16_t)cb_peek(b, v + 8) << 8);
        break;
    }
    case S_COUNT: /* ( c-addr -- addr u ) */
        v = pop();
        push(v + 1);
        push(d_peek(v));
        break;
    case S_LTNUM:
        hld = HOLD_MAX;
        break;
    case S_NUM:
        push_ud(digit(pop_ud()));
        break;
    case S_NUMS: {
        uint32_t u = pop_ud();
        do
            u = digit(u);
        while (u);
        push_ud(0);
        break;
    }
    case S_NUMGT:
        pop_ud();
        push((uint16_t)(uintptr_t)&hold_buf[hld]);
        push(HOLD_MAX - hld);
        break;
    case S_HOLD:
        hold((char)pop());
        break;
    case S_HOLDS: { /* ( addr u ): the string goes in whole, last char first */
        uint16_t u = pop(), a = pop();
        while (u)
            hold((char)d_peek(a + --u));
        break;
    }
    case S_SIGN:
        if ((int16_t)pop() < 0)
            hold('-');
        break;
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
