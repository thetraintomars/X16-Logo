/* stack.h — the evaluator's stack, held in banked RAM (16-bit entries). */
#ifndef STACK_H
#define STACK_H

#include "core/obj.h"

#define STACK_MAX 16384u   /* entries; indices fit in a fixnum */

extern uint16_t sp;        /* number of entries in use */

void stack_init(uint8_t first_bank);
void spush(obj v);
obj  spop(void);
obj  sget(uint16_t i);
void sset(uint16_t i, obj v);

#endif
