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
    case S_DEPTH:
        push((DSP0 - f_dsp) / 2);
        break;
    case S_ABORT:
        f_abort(ERR_ABORT);
    }
}
