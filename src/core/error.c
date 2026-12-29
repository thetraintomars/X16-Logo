/* error.c — error message construction. Messages follow UCBLogo wording. */
#include "core/bank.h"
#include "core/error.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/parse.h"
#include "core/printer.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "services/motion.h"

jmp_buf err_jmp;
uint8_t err_bank;

#define ERR_MAX 120
char err_msg[ERR_MAX + 1];
ZEROPAGE static uint8_t err_len;
uint8_t err_code;
bool err_catchable;
uint8_t err_base;
obj err_last = NIL;

/* one character onto the message being built (err_msg, ERR_MAX
   characters at most: the rest is dropped) */
void err_putc(char c)
{
    if (err_len < ERR_MAX)
        err_msg[err_len++] = c;
    err_msg[err_len] = 0;
}

/* start a message: empty, code 7, catchable by CATCH "ERROR */
void err_begin(void)
{
    err_len = 0;
    err_msg[0] = 0;
    err_code = 7;   /* "... doesn't like ...", the commonest */
    err_catchable = true;
}

/* text onto the message (read at once: may be a BSTR in a bank) */
void err_str(const char *s)
{
    while (*s)
        err_putc(*s++);
}

/* err_obj: far.c, err_obj_impl in unwind.c (|| for the empty word) */

/* err_procref and the messages built from Logo values (err_no_value
   ... err_bad_value) run from code bank BANK_CONTROL (errmsg.c), behind
   far.c's stubs: they run only when an error is reported, so resident
   RAM is better spent elsewhere (2026-12-29: room for Forth inside
   Logo). Those taking a C string (err_simple, err_cant_open) stay here:
   the string may be in the caller's bank. */

void err_throw(void) { err_throw_at(eval_current_proc()); }

void err_rejump(void)
{
    mem_bank_set(err_bank);
    longjmp(err_jmp, 1);
}

obj err_line;

void err_throw_at(obj where)
{
    where = err_where(where);   /* also sets err_line (unwind.c) */
    err_base = err_len;
    if (where != NIL) {
        err_str("  in ");
        err_procref(where);
    }
    /* the handler is in banked code (the REPL): map it in first */
    mem_bank_set(err_bank);
    longjmp(err_jmp, 1);
}

/* an error with a fixed message; code 0 (an internal error) can't be
   caught */
void err_simple(uint8_t code, const char *msg)
{
    err_begin();
    err_code = code;
    err_catchable = code != 0;   /* 0: internal error, as UCBLogo's fatal */
    err_str(msg);
    err_throw();
}

/* The STOP key: error 16, as in UCBLogo, but CATCH "ERROR doesn't catch
   it (UCBLogo's manual: like THROW "TOPLEVEL), so a program that catches
   its errors can still be stopped. */
__attribute__((noinline)) void err_stopped(void)   /* a FAR wrapper too */
{
    sound_stop_all();   /* also the music: songs, BGTONE's queue, notes */
    when_stop_all();   /* and WHEN handlers and moving turtles (when.c) */
    err_begin();
    err_code = 16;
    err_catchable = false;
    err_str("Stopping...");
    err_throw();
}

/* "I can't open file x" (40): LOAD, SAVE, OPENREAD ... */
void err_cant_open(const char *name)
{
    if (hal_full)   /* hal.h: a file to write, and no room on the card */
        write_room(name, 1);
    err_begin();
    err_code = 40;
    err_str("I can't open file ");
    err_str(name);
    err_throw();
}
