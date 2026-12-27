/* fsys.h — what the Forth prototype's two system banks share. */
#ifndef FSYS_H
#define FSYS_H

#include <stdint.h>

extern uint8_t state, tin, cp_idx, def_idx;
extern uint16_t nwords, nnames, cp, kernel_top, dp, base_addr;
extern uint16_t def_word, def_cp, def_nnames;

enum {
    S_DOT, S_UDOT, S_DDOT, S_DOTS, S_CR, S_SPACE, S_SPACES, S_TYPE,
    S_COLON, S_SEMI, S_CONSTANT, S_VARIABLE, S_CREATE, S_ALLOT, S_COMMA,
    S_CCOMMA, S_HERE, S_TICK, S_BTICK, S_IMMEDIATE, S_LITERAL, S_IF,
    S_ELSE, S_THEN, S_BEGIN, S_UNTIL, S_AGAIN, S_WHILE, S_REPEAT, S_DO,
    S_QDO, S_LOOP, S_PLOOP, S_LEAVE, S_EXIT, S_RECURSE, S_PAREN,
    S_BACKSLASH, S_DOTQ, S_DECIMAL, S_HEX, S_WORDS, S_BYE, S_DEPTH,
    S_CHAR, S_BCHAR, S_LBRACKET, S_RBRACKET, S_ABORT, S_DOTPAREN,
    S_COUNT_
};


/* main.c: the headers, and the way into bank 2 */
int16_t find(const char *s, uint8_t len);
uint16_t add_header(const char *s, uint8_t len, uint16_t xt, uint8_t flags,
                    uint16_t val, uint8_t ilen);
void print_n_far(int32_t v);
void print_u_far(uint32_t u);
void words_far(void);
void init_far(void);
void on_error_far(void);

/* sys2.c (bank 2) */
void print_n(int32_t v);
void print_u32(uint32_t u, uint8_t neg);
void words(void);

#endif
