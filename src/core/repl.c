/*
 * repl.c — read-eval-print loop.
 *
 *   ?  prompt for an instruction line
 *   ~  continuation while a [ is open
 *   >  inside TO ... END
 *
 * Prompts and the banner appear only when the console is interactive, so
 * piped test input produces clean output.
 *
 * Also the library loader (autoload_impl): the same line reading and
 * TO ... END handling, with input from a file.
 *
 * Runs from code bank BANK_REPL; reader_parse and proc_define are in
 * BANK_FRONT and reached through their resident wrappers (far.c).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank7.text" rodata = ".bank7.rodata"
#endif

#include <string.h>

#include "core/repl.h"
#include "core/bank.h"
#include "core/error.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/parse.h"
#include "core/printer.h"
#include "core/reader.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"

#define LINE_MAX 512   /* one physical line; instructions can span lines */

static char line[LINE_MAX];
static bool interactive;
static bool from_file;   /* reading a library file (autoload_impl) */

/* Source capture for PO and SAVE (parse.h, proc_source): while src_lb is
   set, read_instruction adds the text of every physical line it reads,
   as typed, to that list. inst_lines and inst_len describe the last
   instruction read: how many physical lines, and the last one's length
   (its text is still in `line`), so a one-line TO title can be kept. */
static lbuild *src_lb;
static uint8_t inst_lines;
static uint16_t inst_len;

/* Read one instruction line (several physical lines while [ is open).
   Returns false at end of input. */
/* One line into `line` from the file being loaded or the console; -1 at
   the end. The only caller of con_readline, so the line editor (about
   700 bytes) is inlined here in this bank instead of in low RAM. */
static __attribute__((noinline)) int get_line(void)
{
    return from_file ? hal_file_readline(line, LINE_MAX - 1)
                     : con_readline(line, LINE_MAX - 1);
}

static bool read_instruction(const char *prompt, obj *out)
{
    bool more = false;   /* continuing an instruction from the last line */
    inst_lines = 0;
    for (;;) {
        if (interactive && !from_file)
            con_puts(more ? "~ " : prompt);
        int n = get_line();
        if (n >= 0) {
            if (inst_lines < 255)
                ++inst_lines;
            inst_len = (uint16_t)n;
            if (src_lb)   /* before the ~ below changes the line */
                lb_add(src_lb, str_new(line, (uint16_t)n));
        }
        if (n < 0) {   /* end of input */
            if (!more)
                return false;
            int8_t r = reader_parse(line, 0, true, out);
            if (r == 1)
                err_simple(7, "']' missing at end of input");
            return true;   /* an open ( is the parser's to report */
        }
        /* a ~ at the end of a line continues the instruction (UCBLogo) */
        uint16_t e = (uint16_t)n;
        while (e > 0 && (line[e - 1] == ' ' || line[e - 1] == '\t'))
            --e;
        bool tilde = e > 0 && line[e - 1] == '~';
        if (tilde)
            line[e - 1] = ' ';
        if (reader_parse(line, (uint16_t)n, more, out) == 0 && !tilde)
            return true;
        more = true;
    }
}

static void define_procedure(obj toks)
{
    obj formals = NIL, lines = NIL;
    PROTECT(toks);

    /* the title as typed, if the TO instruction was one physical line
       (otherwise PO rebuilds it); library files keep no source */
    obj title = NIL;
    if (!from_file && inst_lines == 1)
        title = str_new(line, inst_len);
    PROTECT(title);

    obj rest = cdr(toks);
    if (rest == NIL)
        err_simple(6, "not enough inputs to to");
    obj name = car(rest);
    if (!is_word(name) || (node_extra(name) & (WF_QUOTE | WF_COLON))) {
        err_begin();
        err_str("to doesn't like ");
        err_obj(name);
        err_str(" as input");
        err_throw();
    }

    lbuild fl, ll, sl;
    lb_init(&fl);
    lb_init(&ll);
    lb_init(&sl);
    PROTECT(fl.head);
    PROTECT(ll.head);
    PROTECT(sl.head);
    /* the inputs as written (:a [:b 2] [:c] 3): proc_define checks them */
    for (obj f = cdr(rest); f != NIL; f = cdr(f))
        lb_add(&fl, car(f));

    if (!from_file)
        src_lb = &sl;
    for (;;) {
        obj l;
        obj before = sl.tail;   /* the source so far, without this line */
        if (!read_instruction("> ", &l))
            break;   /* end of input acts as END */
        if (l != NIL && is_word(car(l)) && word_canon(car(l)) == w_end) {
            /* the END line isn't kept: PO prints its own */
            if (before == NIL)
                sl.head = sl.tail = NIL;
            else {
                node_set_b(before, NIL);
                sl.tail = before;
            }
            break;
        }
        if (l != NIL)
            lb_add(&ll, l);
    }
    src_lb = NULL;
    formals = fl.head;
    lines = ll.head;
    proc_define(name, formals, lines);
    if (from_file) {
        /* library procedures are buried: kept out of listings */
        obj c = word_canon(name);
        node_set_extra(c, (uint8_t)(node_extra(c) | WF_BURIED));
    } else {
        proc_set_source(word_proc(name), cons(title, sl.head));
        print_obj(name, false, (putc_fn)con_putc);
        con_puts(" defined\n");
    }
    UNPROTECT(5);
}

/* ---- the library ----------------------------------------------------- */

/* "I don't know how to X": look for LOGOLIB/X.LG (as UCBLogo does), load
   it and output X's procedure, or NIL. A library file may only define
   procedures (TO ... END), so loading never runs Logo code: this is
   called from the parser in the middle of reading a line. The names are
   buried and the file is closed even if it has an error. */
BANKED_ENTRY obj autoload_impl(obj word)
{
    if (from_file || !is_word(word))
        return NIL;   /* no loads inside loads */
    /* the file name: LOGOLIB/ + the name in upper case + .LG, for names
       of letters, digits and dots only */
    static char name[8 + 12 + 4];
    char *p = name;
    for (const char *d = "LOGOLIB/"; *d; ++d)
        *p++ = *d;
    char w[WORD_MAX + 1];
    uint8_t n = word_text(word, w);
    if (n == 0 || n > 12)
        return NIL;
    for (uint8_t i = 0; i < n; ++i) {
        char c = w[i];
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 32);
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.'))
            return NIL;
        *p++ = c;
    }
    for (const char *d = ".LG"; *d; ++d)
        *p++ = *d;
    *p = 0;
    if (!hal_file_open(name))
        return NIL;

    /* errors inside the file: close it, then pass the error on */
    jmp_buf outer;
    uint8_t outer_bank = err_bank;
    memcpy(outer, err_jmp, sizeof outer);
    PROTECT(word);
    if (setjmp(err_jmp)) {
        hal_file_close();
        from_file = false;
        memcpy(err_jmp, outer, sizeof outer);
        err_bank = outer_bank;
        /* no bank switch: the outer handler is the REPL, in this bank,
           which err_throw has already mapped (banked code must not
           write the bank register, see bank.h) */
        longjmp(err_jmp, 1);
    }
    err_bank = mem_bank_get();
    from_file = true;
    obj toks;
    while (read_instruction("", &toks)) {
        if (toks == NIL)
            continue;
        obj first = car(toks);
        if (!is_word(first) || word_canon(first) != w_to) {
            err_begin();
            err_str(name);
            err_str(" may only define procedures");
            err_throw();
        }
        define_procedure(toks);
    }
    from_file = false;
    hal_file_close();
    memcpy(err_jmp, outer, sizeof outer);
    err_bank = outer_bank;
    UNPROTECT(1);
    return word_proc(word);
}

/* ---- READLIST / READWORD ----------------------------------------------
   One line from the keyboard (or the test file): READLIST outputs it as
   a list (brackets make sublists, nothing is run), READWORD as a single
   word, spaces and all. At the end of input, READLIST outputs the empty
   word, as UCBLogo does. The REPL's line buffer is free while a program
   runs, so they share it. */
BANKED_ENTRY obj p_readlist(void)
{
    obj out;
    if (!read_instruction("", &out))
        return word_from_text("", 0);
    return out;
}

BANKED_ENTRY obj p_readword(void)
{
    int n = get_line();
    if (n < 0)
        return NIL;   /* end of input: [] */
    if (n > WORD_MAX)
        n = WORD_MAX;
    return intern(line, (uint8_t)n);
}

/* ---- READCHAR / READCHARS / KEYP --------------------------------------
   Characters from the input stream (con_getc): the keyboard, without
   echo and without waiting for Return, so games can read single keys
   (the arrow keys come as their codes: ASCII READCHAR is 145 for up). As
   in UCBLogo, reading from a file reads its characters in order, so the
   rest of a line is then read as instructions; at the end of input
   READCHAR outputs []. */
BANKED_ENTRY obj p_readchar(void)
{
    int c = con_getc();
    if (c < 0)
        return NIL;
    char ch = (char)c;
    return intern(&ch, 1);
}

/* READCHARS n: n characters as one word ([] if none are left) */
BANKED_ENTRY obj p_readchars(void)
{
    int32_t n = arg_int(0);
    if (n > WORD_MAX)
        n = WORD_MAX;
    uint8_t k = 0;
    while (k < n) {
        int c = con_getc();
        if (c < 0)
            break;
        line[k++] = (char)c;   /* the REPL's line is free while running */
    }
    return k ? intern(line, k) : NIL;
}

BANKED_ENTRY obj p_keyp(void) { return truth_obj(con_keyp()); }

/* ---- ERROR -----------------------------------------------------------
   The error just caught, as UCBLogo describes it: [code message
   procedure line]. The message is one word, spaces and all; the
   procedure is where the error happened ([] at top level). The line is
   always [] here: X16 Logo doesn't keep the source text of a running
   instruction. */
static obj error_list(void)
{
    uint8_t n = (uint8_t)strlen(err_msg);
    obj where = NIL;
    if (n > err_base + 5)   /* "  in <procedure>" */
        where = word_from_text(err_msg + err_base + 5, (uint8_t)(n - err_base - 5));
    PROTECT(where);
    obj msg = word_from_text(err_msg, err_base);
    PROTECT(msg);
    obj l = cons(mkfix(err_code), cons(msg, cons(where, cons(NIL, NIL))));
    UNPROTECT(2);
    return l;
}

/* ERROR outputs the last caught error once, then [] */
BANKED_ENTRY obj p_error(void)
{
    obj e = err_last;
    err_last = NIL;
    return e;
}

static void banner(void)
{
    con_puts("X16 Logo 0.3 - ");
    con_putu(heap_free());
    con_puts(" nodes free\n");
}

BANKED_ENTRY void repl_run_impl(void)
{
    interactive = con_interactive();
    logo_quit = false;
    if (interactive)
        banner();

    /* errors longjmp back here; this bank must be mapped when they do */
    err_bank = mem_bank_get();
    for (;;) {
        if (setjmp(err_jmp)) {
            /* error: message is in err_msg. Inside CATCH "ERROR the
               program carries on after the CATCH; otherwise unwind and
               report it. */
            gc_protect_restore(0);
            src_lb = NULL;   /* an error inside TO ... END */
            if (err_catchable && eval_catch_error()) {
                err_last = error_list();
                eval_resume();
            } else {
                eval_reset();
                err_last = NIL;   /* ERROR: only caught errors */
                if (err_msg[0]) {   /* THROW "TOPLEVEL: nothing */
                    con_puts(err_msg);
                    con_putc('\n');
                }
            }
        }
        if (logo_quit)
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
