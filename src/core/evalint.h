/* evalint.h — the evaluator's stack layout, shared by eval.c (resident)
   and unwind.c (code bank 8: THROW, CATCH "ERROR, unwinding after an
   error). Not for primitives. */
#ifndef EVALINT_H
#define EVALINT_H

#include "core/obj.h"

#define K_DONE     FIXC(1)
#define K_SEQ_STMT FIXC(3)   /* a value left over is an error          */
#define K_SEQ_RUN  FIXC(4)   /* the last value is passed to the caller */
/* K_PROCRET+k: return from a procedure whose frame has k old values.
   K_NOVALUE is added when a tail call in statement position reused the
   frame: the procedure that owned it wanted no value, so one arriving at
   the return is an error ("You don't say what to do with ..."). */
#define K_PROCRET0    FIXC(128)
#define K_PROCRETLAST FIXC(255)
#define K_NOVALUE     64
#define K_NARGS(k)    ((uint8_t)(((k) - K_PROCRET0) & 63))
#define K_REPEAT   FIXC(6)
#define K_LOOP     FIXC(7)   /* a loop frame below (prims/loops.c)      */
#define K_CATCH    FIXC(8)   /* a CATCH's instruction list has finished */
#define K_WHEN     FIXC(9)   /* a WHEN handler has returned (services/when.c) */
#define K_WAIT     FIXC(10)  /* WAIT: [start][ticks] below (2 fixnums each), a frame a step */
/* PAUSE: [prev pause_at][proc or NIL][rp][K_PAUSE], the machine then
   returns to the REPL, which runs lines above it (core/debug.c); never
   popped by the machine (CONTINUE takes it away) */
#define K_PAUSE    FIXC(11)
/* ERRACT running after an error: [prev pause_at][K_ERRACT] on top of the
   stack as the error left it; when the REPL finds it on top again it
   finishes the error (core/repl.c) */
#define K_ERRACT   FIXC(12)
/* a macro's call: when it returns, its output list runs in its place */
#define K_MACRO    FIXC(13)
/* K_MACRO popped, v the macro's output: error unless a list; tidies the
   stack below for RUNning it (prims/redef.c, through far.c) */
void macro_check(obj v);
/* GOTO pargs[0] in a procedure (prims/redef.c, through far.c): find its
   TAG (an error if none), leave the procedure's loops, CATCH and RUN
   lists, and put its body from the TAG on the stack to run */
void goto_jump(void);
/* K_ARG+i: the call tree is i+1 entries below, with inputs 0..i-1 above
   it; the value in val is input i */
#define K_ARG0     FIXC(16)
#define K_ARGLAST  FIXC(16 + ARGS_MAX)

#define NONE 0xFFFFu

/* procedure frame slots, relative to fp (which holds K_PROCRET+k) */
#define F_BINDS   1
#define F_SAVED   2
#define F_PROC    3
#define F_PREV_RP 4
#define F_PREV_FP 5
#define F_FIXED   5   /* slots below K_PROCRET+k before the old values */

/* evaluator registers (eval.c) */
extern uint16_t eval_fp, eval_rp;   /* procedure frame, REPEAT frame, or NONE */

/* resident, bank-safe: put back the bindings frame f (k old values) saved */
void eval_restore_frame(uint16_t f, uint8_t k);

/* unwind.c, through far.c (each may unwind fp, rp, xp and sp; the
   evaluator then sets its value and mode) */
void unwind_to(uint16_t limit);   /* every frame above stack index limit */
bool throw_find(void);            /* THROW on pargs: true if caught      */
bool catch_error(void);           /* to the innermost CATCH "ERROR       */
bool catch_wanted(void);          /* OUTPUT/STOP: a wanted CATCH in the way (or a RUNRESULT: error) */
void catch_start(void);           /* CATCH on pargs: push its frame      */
bool test_get(void);              /* IFTRUE/IFFALSE: run the list?       */
extern obj catch_trees;           /* ... and the list to run             */
obj repeat_next_slow(obj i, obj count); /* REPEAT counts beyond fixnums (evalslow.c) */
/* PAUSE and CONTINUE (core/pause.c, through far.c) */
enum { PAUSE_START, PAUSE_CONTINUE, PAUSE_RESET,
       ERR_KEEP, ERR_SHOW };   /* LASTERROR (pause.c): keep, print again */
obj pause_op(uint8_t op);

#endif
