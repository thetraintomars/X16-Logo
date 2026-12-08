/* error.c — error message construction. Messages follow UCBLogo wording. */
#include "core/error.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/printer.h"
#include "hal/hal.h"
#include "prims/prims.h"

jmp_buf err_jmp;
uint8_t err_bank;

#define ERR_MAX 120
char err_msg[ERR_MAX + 1];
static uint8_t err_len;

static void err_putc(char c)
{
    if (err_len < ERR_MAX)
        err_msg[err_len++] = c;
    err_msg[err_len] = 0;
}

void err_begin(void)
{
    err_len = 0;
    err_msg[0] = 0;
}

void err_str(const char *s)
{
    while (*s)
        err_putc(*s++);
}

void err_obj(obj o) { print_obj(o, true, err_putc); }

void err_procref(obj p)
{
    if (IS_FIX(p))
        err_str(prims[fixval(p)].name);
    else if (is_tag(p, T_PROC))   /* a template shows with its brackets */
        print_obj(node_a(p), true, err_putc);
    else
        print_obj(p, false, err_putc);
}

void err_throw(void)
{
    obj where = eval_current_proc();
    if (where != NIL) {
        err_str("  in ");
        err_procref(where);
    }
    /* the handler is in banked code (the REPL): map it in first */
    mem_bank_set(err_bank);
    longjmp(err_jmp, 1);
}

void err_simple(const char *msg)
{
    err_begin();
    err_str(msg);
    err_throw();
}

void err_no_value(obj word)
{
    err_begin();
    print_obj(word, false, err_putc);
    err_str(" has no value");
    err_throw();
}

void err_dont_know(obj word)
{
    err_begin();
    err_str("I don't know how to ");
    print_obj(word, false, err_putc);
    err_throw();
}

void err_not_enough(obj procref)
{
    err_begin();
    err_str("not enough inputs to ");
    err_procref(procref);
    err_throw();
}

void err_too_many(obj procref)
{
    err_begin();
    err_str("too many inputs to ");
    err_procref(procref);
    err_throw();
}

void err_didnt_output(obj callee, obj caller)
{
    err_begin();
    err_procref(callee);
    err_str(" didn't output to ");
    err_procref(caller);
    err_throw();
}

void err_dont_say(obj value)
{
    err_begin();
    err_str("You don't say what to do with ");
    err_obj(value);
    err_throw();
}

void err_bad_input(obj value)
{
    err_begin();
    err_str(prims[cur_prim].name);
    err_str(" doesn't like ");
    err_obj(value);
    err_str(" as input");
    err_throw();
}
