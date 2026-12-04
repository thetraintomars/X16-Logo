/* eval.h — the evaluator: an explicit-stack machine over call trees. */
#ifndef EVAL_H
#define EVAL_H

#include "core/obj.h"

void eval_init(void);
void eval_line(obj tokens);        /* run one top-level instruction line */
void eval_reset(void);             /* after an error: restore bindings    */
obj  eval_current_proc(void);      /* procref running now, or NIL         */

/* services for primitives */
void eval_local(obj word);
obj  eval_repcount(void);

#endif
