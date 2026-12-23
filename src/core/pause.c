/*
 * pause.c — PAUSE and CONTINUE's frames (core/debug.c describes how a
 * pause works). Code bank BANK_EVALSLOW (19), through far.c wrappers:
 * it had the room (from 17 on 2026-12-23, for WHEN [beat]).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank19.text" rodata = ".bank19.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/eval.h"
#include "core/evalint.h"
#include "core/stack.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "services/motion.h"

static obj start(void)
{
    con_puts(BSTR("Pausing...\n"));
    spush(stack_enc(pause_at));
    spush(eval_fp == NONE ? NIL : sget(eval_fp - F_PROC));
    spush(stack_enc(eval_rp));
    spush(K_PAUSE);
    pause_at = sp - 1;
    spush(K_DONE);   /* the machine returns to the REPL */
    return NOVALUE;
}

/* CONTINUE: what PAUSE outputs (NOVALUE: nothing) */
static obj cont(void)
{
    if (!pause_at) {   /* UCBLogo's words: PAUSE is a CATCH there */
        err_begin();
        err_catchable = false;
        err_code = 14;
        err_str(BSTR("Can't find catch tag for pause"));
        err_throw_at(NIL);
    }
    obj v = pargc ? pargs[0] : NOVALUE;
    uint16_t m = pause_at;
    unwind_to(m);
    eval_rp = stack_dec(sget(m - 1));
    pause_at = stack_dec(sget(m - 3));
    sp = m - 3;
    return v;
}

/* after an error in a pause: back to its prompt */
static obj reset(void)
{
    unwind_to(pause_at);
    eval_rp = stack_dec(sget(pause_at - 1));
    sp = pause_at + 1;
    pargc = 0;
    mt_inwait = 0;   /* a WAIT stopped part way */
    return NIL;
}

/* far.c pause_op: PAUSE_START (NOVALUE), PAUSE_CONTINUE (what the PAUSE
   outputs), PAUSE_RESET */
BANKED_ENTRY obj pause_op_impl(uint8_t op)
{
    if (op == PAUSE_RESET)
        macro_skip = NIL;   /* an error in a pause: a MACROEXPAND cut short */
    return op == PAUSE_START ? start() : op == PAUSE_CONTINUE ? cont() : reset();
}
