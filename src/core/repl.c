/*
 * repl.c — read-eval-print loop.
 *
 *   ?  prompt for an instruction line
 *   ~  continuation while a [ is open
 *   >  inside TO ... END
 *
 * Prompts and the banner appear only when the console is interactive, so
 * piped test input produces clean output.
 */
#include "core/repl.h"
#include "core/error.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/memmap.h"
#include "core/parse.h"
#include "core/printer.h"
#include "core/reader.h"
#include "core/stack.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"

#define LINE_MAX 512

static char line[LINE_MAX];
static bool interactive;
static bool quit;

void repl_quit(void) { quit = true; }

bool logo_init(void)
{
    uint16_t banks = mem_bank_count();
    if (banks < MIN_BANKS)
        return false;
    uint16_t heap_banks = banks - HEAP_BANK0;
    if (heap_banks > HEAP_BANKS_MAX)
        heap_banks = HEAP_BANKS_MAX;
    heap_init(HEAP_BANK0, (uint8_t)heap_banks);
    stack_init(STACK_BANK0);
    eval_init();
    words_init();
    prims_init();
    return true;
}

/* Read one instruction line (several physical lines while [ is open).
   Returns false at end of input. */
static bool read_instruction(const char *prompt, obj *out)
{
    uint16_t len = 0;
    for (;;) {
        if (interactive)
            con_puts(len ? "~ " : prompt);
        int n = con_readline(line + len, (uint16_t)(LINE_MAX - len - 1));
        bool eof = n < 0;
        if (eof) {
            if (len == 0)
                return false;
            n = 0;
        }
        len = (uint16_t)(len + n);
        if (reader_parse(line, len, out) == 0)
            return true;
        if (eof)
            err_simple("']' missing at end of input");
        if (len >= LINE_MAX - 2)
            err_simple("Line too long");
        line[len++] = '\n';
    }
}

static void define_procedure(obj toks)
{
    obj formals = NIL, lines = NIL;
    PROTECT(toks);

    obj rest = cdr(toks);
    if (rest == NIL)
        err_simple("not enough inputs to to");
    obj name = car(rest);
    if (!is_word(name) || (node_extra(name) & (WF_QUOTE | WF_COLON))) {
        err_begin();
        err_str("to doesn't like ");
        err_obj(name);
        err_str(" as input");
        err_throw();
    }

    lbuild fl, ll;
    lb_init(&fl);
    lb_init(&ll);
    PROTECT(fl.head);
    PROTECT(ll.head);
    for (obj f = cdr(rest); f != NIL; f = cdr(f)) {
        obj x = car(f);
        if (!is_word(x) || !(node_extra(x) & WF_COLON)) {
            err_begin();
            err_str("to doesn't like ");
            err_obj(x);
            err_str(" as input");
            err_throw();
        }
        lb_add(&fl, node_c(x));
    }

    for (;;) {
        obj l;
        if (!read_instruction("> ", &l))
            break;   /* end of input acts as END */
        if (l != NIL && is_word(car(l)) && word_canon(car(l)) == w_end)
            break;
        if (l != NIL)
            lb_add(&ll, l);
    }
    formals = fl.head;
    lines = ll.head;
    proc_define(name, formals, lines);
    print_obj(name, false, (putc_fn)con_putc);
    con_puts(" defined\n");
    UNPROTECT(3);
}

static void banner(void)
{
    con_puts("X16 Logo 0.2 - ");
    con_putu(heap_free());
    con_puts(" nodes free\n");
}

void repl_run(void)
{
    interactive = con_interactive();
    quit = false;
    if (interactive)
        banner();

    for (;;) {
        if (setjmp(err_jmp)) {
            /* error: message is in err_msg; unwind and carry on */
            eval_reset();
            gc_protect_restore(0);
            con_puts(err_msg);
            con_putc('\n');
        }
        if (quit)
            break;
        obj toks;
        if (!read_instruction("? ", &toks))
            break;
        if (toks == NIL)
            continue;
        obj first = car(toks);
        if (is_word(first) && word_canon(first) == w_to) {
            define_procedure(toks);
            continue;
        }
        eval_line(toks);
    }
}
