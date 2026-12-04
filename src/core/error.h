/* error.h — Logo error reporting via longjmp back to the top level. */
#ifndef ERROR_H
#define ERROR_H

#include <setjmp.h>

#include "core/obj.h"

#define NORETURN __attribute__((noreturn))

extern jmp_buf err_jmp;
extern uint8_t err_bank;   /* code bank to map before jumping to err_jmp */
extern char err_msg[];

/* Build a message piece by piece, then throw. */
void err_begin(void);
void err_str(const char *s);
void err_obj(obj o);          /* printed as SHOW would print it */
void err_procref(obj p);      /* name of a primitive or procedure */
NORETURN void err_throw(void);

NORETURN void err_simple(const char *msg);
NORETURN void err_no_value(obj word);
NORETURN void err_dont_know(obj word);
NORETURN void err_not_enough(obj procref);
NORETURN void err_too_many(obj procref);
NORETURN void err_didnt_output(obj callee, obj caller);
NORETURN void err_dont_say(obj value);
NORETURN void err_bad_input(obj value);   /* "<current prim> doesn't like" */

#endif
