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
 * Also reading files with the same line reading and TO ... END handling:
 * the library (autoload_impl, "I don't know how to X") and LOAD
 * (p_dotload, .LOAD).
 *
 * Runs from code bank BANK_REPL; reader_parse and proc_define are in
 * BANK_FRONT and reached through their resident wrappers (far.c).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank7.text" rodata = ".bank7.rodata"
#endif

#include <string.h>

#include "core/repl.h"
#include "services/motion.h"
#include "core/bank.h"
#include "core/error.h"
#include "core/eval.h"
#include "core/evalint.h"
#include "core/heap.h"
#include "core/number.h"
#include "services/editor.h"
#include "core/history.h"
#include "core/parse.h"
#include "core/printer.h"
#include "core/reader.h"
#include "core/word.h"
#include "services/edbuf.h"
#include "core/stack.h"
#include "core/memmap.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "services/turtle.h"

#define LINE_MAX 512   /* one physical line; instructions can span lines */

static char line[LINE_MAX];
static bool interactive;
/* the file being read (read_file), -1 for the console; and whether it
   is a LOAD (procedures keep their source, aren't buried, nothing is
   printed) rather than the library */
static int8_t in_file = -1;
static uint8_t loading;   /* read_file's load: 0 a library file */
static bool load_verbose;   /* LOAD says "x defined" (not (LOAD "f "QUIET), EDIT) */
#define IN_EDITOR HAL_FILES   /* in_file: reading the editor's text back */

/* far.c wrappers for EDIT's other banks */
void edit_fill(obj x);
extern uint8_t ed_keep;   /* prims/edhook.c */

/* Source capture for PO and SAVE (parse.h, proc_source): while src_lb is
   set, read_instruction adds the text of every physical line it reads,
   as typed, to that list. inst_lines and inst_len describe the last
   instruction read: how many physical lines, and the last one's length
   (its text is still in `line`), so a one-line TO title can be kept. */
static lbuild *src_lb;
/* the procedure whose TO ... END is being read (else NIL), for the
   message when an END line turns up inside an unfinished instruction:
   that is a mistake (UCBLogo), not more of the instruction */
static obj to_name;
static uint8_t inst_lines;
static uint16_t inst_len;

/* Read one instruction line (several physical lines while [ is open).
   Returns false at end of input. */
/* the line of the file (or editor text) being read, from 1, for "Line n
   is too long"; 0 while READLIST reads a stream (not counted) */
static uint16_t file_line
#if defined(HAL_X16)
    __attribute__((section(".bank7.data")))   /* not resident RAM */
#endif
    ;

/* One line into `line` from the file being loaded or the console; -1 at
   the end. */
static __attribute__((noinline)) int get_line(void)
{
    int n;
    if (in_file >= 0) {   /* the editor's text or a file */
        n = in_file == IN_EDITOR ? edit_readline(line, LINE_MAX - 1)
                                 : hal_freadline(in_file, line, LINE_MAX - 1);
    } else {
        n = con_readline(line, LINE_MAX - 1);
    }
    /* LOAD, F2, READLIST, and typing from a stream (the host, the tests):
       never run a line cut short (from the editor the message shows
       there, the text kept). Typing at the X16's prompt stops at the
       limit instead. */
    if (n >= 0 && (n & HAL_LONG)) {
        /* file_line is 0 at the console: LOAD and READLIST put it back */
        err_too_long(file_line, TOO_LONG_LINE);   /* LINE_MAX - 2 */
        err_throw();
    }
    if (in_file >= 0) {
        if (file_line)
            ++file_line;
        return n;
    }
    if (n >= 0 && con_dribble >= 0) {   /* DRIBBLE: the typing too */
        for (int i = 0; i < n; ++i)
            hal_fputc(con_dribble, line[i]);
        hal_fputc(con_dribble, '\n');
    }
    return n;
}

/* ---- history (core/history.c) ------------------------------------------
   Remember a line typed at the prompt for the line editors' Up key:
   not an empty line, nor the same line again; the newest HISTORY_MAX. */
void history_add(const char *s, uint16_t n)
{
    if (n == 0)
        return;
    if (history != NIL) {   /* the same as the last? */
        uint16_t i = 0;
        obj c = car(history);
        bool same = true;
        for (; c != NIL && same; c = node_c(c)) {
            uint8_t k = node_extra(c);
            for (uint8_t j = 0; j < k; ++j, ++i)
                if (i >= n || node_byte(c, (uint8_t)(2 + j)) != (uint8_t)s[i]) {
                    same = false;
                    break;
                }
        }
        if (same && i == n)
            return;
    }
    history = cons(str_new(s, n), history);   /* cons protects its inputs */
    obj l = history;
    for (uint8_t k = 1; k < HISTORY_MAX && cdr(l) != NIL; ++k)
        l = cdr(l);
    node_set_b(l, NIL);   /* forget the oldest */
}

/* data (READLIST): only an open [ or { (or a ~) carries on to the next
   line, as in UCBLogo; an open ( is just a word in the data */
static bool read_instruction(const char *prompt, obj *out, bool data)
{
    bool more = false;   /* continuing an instruction from the last line */
    bool quiet = false;  /* WHEN handlers ran and printed nothing */
    inst_lines = 0;
    for (;;) {
        if (interactive && in_file < 0 && !quiet) {   /* prompts: on the screen */
            int8_t w = con_output;
            con_output = -1;
            con_puts(more ? "~ " : prompt);
            con_output = w;
        }
        /* WHEN handlers may interrupt the typing only at the top level:
           with nothing running (an empty stack), not in READLIST */
        con_wake = sp == 0;
        quiet = false;
        int n = get_line();
        con_wake = 0;
        if (n == CON_EVENT) {
            /* a WHEN handler fired while a line was being typed: run it
               (a live system: they run at the prompt too), then prompt
               again; the line editor brings the text back. One at a
               time: keys typed get a look between them. */
            obj h = when_take();
            if (h != NIL)
                eval_call(h);
            quiet = con_event_quiet();   /* else a new prompt, below its output */
            continue;
        }
        if (n == CON_STOP) {
            /* the STOP key: at an empty prompt, a new prompt, with WHEN
               handlers removed and moving turtles stopped (as STOP in a
               program does, through err_stopped); in the middle of an
               instruction (a [ still open, a TO body) or of READLIST,
               give it up and stop */
            if (!more && *prompt == '?' && sp == 0) {
                when_stop_all();
                sound_stop_all();   /* and the music: songs, BGTONE, notes */
                quiet = false;
                continue;
            }
            err_stopped();
        }
        if (n >= 0 && more) {
            /* "end" alone on a line while a ( [ or { is still open: the
               open one was a mistake (in a TO body or not, as UCBLogo) */
            const char *p = line, *q = line + n;
            while (p < q && (*p == ' ' || *p == '\t'))
                ++p;
            while (q > p && (q[-1] == ' ' || q[-1] == '\t'))
                --q;
            if (q - p == 3 && (p[0] | 0x20) == 'e' && (p[1] | 0x20) == 'n' &&
                (p[2] | 0x20) == 'd') {
                err_begin();
                err_code = 10;
                err_str(BSTR("END inside multi-line instruction"));
                if (to_name != NIL) {
                    err_str(BSTR(" in "));
                    err_obj(to_name);
                }
                err_throw_at(NIL);
            }
        }
        if (n >= 0) {
            if (inst_lines < 255)
                ++inst_lines;
            inst_len = (uint16_t)n;
            if (src_lb)   /* before the ~ below changes the line */
                lb_add(src_lb, str_new(line, (uint16_t)n));
            if (in_file < 0 && *prompt)   /* typed at a prompt (not READLIST) */
                history_add(line, (uint16_t)n);
        }
        if (n < 0) {   /* end of input */
            if (!more)
                return false;
            int8_t r = reader_parse(line, 0, true, out);
            if (r == 1)
                err_simple(7, BSTR("']' missing at end of input"));
            return true;   /* an open ( is the parser's to report */
        }
        /* a ~ at the end of a line continues the instruction (UCBLogo) */
        uint16_t e = (uint16_t)n;
        while (e > 0 && (line[e - 1] == ' ' || line[e - 1] == '\t'))
            --e;
        bool tilde = e > 0 && line[e - 1] == '~';
        if (tilde)
            line[e - 1] = ' ';
        int8_t r = reader_parse(line, (uint16_t)n, more, out);
        if ((r == 0 || (r == 2 && data)) && !tilde)
            return true;
        more = true;
    }
}

/* TO or .MACRO: a procedure definition follows */
static bool is_to_word(obj w)
{
    if (!is_word(w))
        return false;
    w = word_canon(w);
    return w == w_to || w == w_macro;
}

static void define_procedure(obj toks)
{
    obj formals = NIL, lines = NIL;
    PROTECT(toks);

    /* the title as typed, if the TO instruction was one physical line
       (otherwise PO rebuilds it); library files keep no source */
    bool library = in_file >= 0 && !loading;
    obj title = NIL;
    if (!library && inst_lines == 1)
        title = str_new(line, inst_len);
    PROTECT(title);

    obj rest = cdr(toks);
    obj to = word_canon(car(toks));
    uint8_t pf = to == w_macro ? PF_MACRO : 0;
    if (rest == NIL) {
        err_begin();
        err_code = 6;
        err_str(BSTR("not enough inputs to "));
        err_obj(to);
        err_throw();
    }
    obj name = car(rest);
    if (!is_word(name) || (node_extra(name) & (WF_QUOTE | WF_COLON))) {
        err_begin();
        err_obj(to);
        err_str(BSTR(" doesn't like "));
        err_obj(name);
        err_str(BSTR(" as input"));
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

    if (!library)
        src_lb = &sl;
    to_name = name;
    for (;;) {
        obj l;
        obj before = sl.tail;   /* the source so far, without this line */
        if (!read_instruction(BSTR("> "), &l, false))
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
    to_name = NIL;
    formals = fl.head;
    lines = ll.head;
    proc_define(name, formals, lines, pf);
    if (library) {
        /* library procedures are buried: kept out of listings */
        obj c = word_canon(name);
        node_set_extra(c, (uint8_t)(node_extra(c) | WF_BURIED));
    } else {
        proc_set_source(word_proc(name), cons(title, sl.head));
        if (in_file < 0 || load_verbose) {   /* typed, or LOAD: say so */
            print_obj(name, false, (putc_fn)con_putc);
            con_puts(BSTR(" defined\n"));
        }
    }
    UNPROTECT(5);
}

/* ---- reading files: the library and LOAD ---------------------------- */

/* Read the open file h to its end. TO ... END defines procedures; any
   other instruction is an error in a library file (so loading one never
   runs Logo code: it happens in the middle of parsing a line) and is
   collected for LOAD, which runs them all once the file is read. Errors
   close the file and pass on. name is for messages. */
/* load: 0 a library file (procedures only), 1 the editor's text (its
   other instructions as one list), 2 LOAD (one list per instruction, so
   each is parsed only after the one before has run: a file can LOAD
   another, then call its procedures, as in UCBLogo) */
static obj read_file(int8_t h, uint8_t load, const char *name)
{
    lbuild run;
    lb_init(&run);
    PROTECT(run.head);
    jmp_buf outer;
    uint8_t outer_bank = err_bank;
    uint16_t outer_line = file_line;   /* a LOAD inside a LOAD */
    memcpy(outer, err_jmp, sizeof outer);
    if (setjmp(err_jmp)) {
        hal_fclose(h);
        in_file = -1;
        file_line = outer_line;
        memcpy(err_jmp, outer, sizeof outer);
        err_bank = outer_bank;
        err_rejump();   /* maps the outer handler's bank (bank.h) */
    }
    err_bank = mem_bank_get();
    in_file = h;
    file_line = 1;
    loading = load;
    obj toks = NIL;
    PROTECT(toks);
    while (read_instruction("", &toks, false)) {
        if (toks == NIL)
            continue;
        obj first = car(toks);
        if (is_to_word(first)) {
            define_procedure(toks);
        } else if (load == 2) {
            lb_add(&run, toks);   /* LOAD runs each in turn */
        } else if (load) {
            for (obj t = toks; t != NIL; t = cdr(t))
                lb_add(&run, car(t));   /* one list: RUN runs them in turn */
        } else {
            err_begin();
            err_str(name);
            err_str(BSTR(" may only define procedures"));
            err_throw();
        }
    }
    in_file = -1;
    file_line = outer_line;
    hal_fclose(h);
    memcpy(err_jmp, outer, sizeof outer);
    err_bank = outer_bank;
    UNPROTECT(2);
    return run.head;
}

/* "I don't know how to X": look for LOGOLIB/X.LG (as UCBLogo does), load
   it and output X's procedure, or NIL. Its procedures are buried. */
BANKED_ENTRY obj autoload_impl(obj word)
{
    if (in_file >= 0 || !is_word(word))
        return NIL;   /* no loads inside loads */
    /* the file name: LOGOLIB/ + the name in upper case + .LG, for names
       of letters, digits and dots only */
    static char name[8 + 12 + 4];
    char *p = name;
    for (const char *d = "LOGOLIB/"; *d; ++d)
        *p++ = *d;
    uint8_t n = word_text(word, txt_a);   /* a shared buffer, not 256
                                             bytes of C stack */
    if (n == 1 && txt_a[0] == '`') {   /* backquote: BACKQUOTE.LG */
        const char *b = BSTR("BACKQUOTE");
        for (n = 0; b[n]; ++n)
            txt_a[n] = b[n];
    }
    if (n == 0 || n > 12)
        return NIL;
    for (uint8_t i = 0; i < n; ++i) {
        char c = txt_a[i];
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 32);
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.'))
            return NIL;
        *p++ = c;
    }
    for (const char *d = ".LG"; *d; ++d)
        *p++ = *d;
    *p = 0;
    int8_t h = hal_fopen(name, 'r');
    if (h < 0)
        return NIL;
    PROTECT(word);
    read_file(h, 0, name);
    UNPROTECT(1);
    return word_proc(word);
}

/* .LOAD "name [QUIET]: define the file's procedures (keeping their
   source; each says "x defined" unless QUIET) and output its other
   instructions, a list for each. LOAD (lib/LOGOLIB/LOAD.LG) runs them
   in turn, then STARTUP. */
BANKED_ENTRY obj p_dotload(void)
{
    load_verbose = !quiet_arg(1);   /* (LOAD "f "QUIET): no "x defined" */
    char *name = file_name_arg(0);
    int8_t h = hal_fopen(name, 'r');
    if (h < 0)
        err_cant_open(name);
    return read_file(h, 2, name);
}

/* ---- EDIT ------------------------------------------------------------
   .EDIT contents: edit the text PO gives for it (or "to name"/"end" for
   a new procedure) in the full-screen editor (services/editor.c), then,
   if the editing ended with Esc, read the text back as LOAD reads a file:
   procedures are defined (keeping the text as edited), and the other
   instructions are output for EDIT (lib/LOGOLIB/EDIT.LG) to run. An error
   in reading it back goes back into the editor with the message shown;
   STOP leaves everything as it was. [] edits the last contents again.

   The text is kept in the top banks of the evaluator stack
   (services/edbuf.c), free unless EDIT is used deep in a recursion.

   (.EDIT "name "file), for EDITFILE: edit the file itself (empty if it
   isn't there yet); F2 writes the text back to the file, then reads it
   as above. (.EDIT []) after that edits the same file again. */
obj ed_last;   /* the last contents edited (a GC root, eval.c) */
static bool ed_file   /* ed_last was a file: its name is in ed_fname */
#if defined(HAL_X16)
    __attribute__((section(".bank7.data")))
#endif
    ;
static char ed_fname[HAL_NAME_MAX + 1]   /* as given, SETPREFIX applied */
#if defined(HAL_X16)
    __attribute__((section(".bank7.data")))
#endif
    ;

/* open ed_fname (hal_fopen can't read bank 7's data: copy it to txt_b) */
static int8_t ed_fopen(char mode)
{
    memcpy(txt_b, ed_fname, sizeof ed_fname);
    return hal_fopen(txt_b, mode);
}

BANKED_ENTRY obj p_dotedit(void)
{
    obj x = pargs[0];
    if (x != NIL) {
        ed_file = pargc > 1;
        if (ed_file)
            memcpy(ed_fname, file_name_arg(0), sizeof ed_fname);
        ed_last = x;
    }
    x = ed_last;
    const char *msg = ed_keep == 2 ? err_msg : NULL;
    if (ed_keep) {   /* .EDLINES filled it: open it as it is */
        ed_keep = 0;
        goto run;
    }
    if (sp >= (uint16_t)(STACK_BANKS - ED_BANKS) * 4096u)
        err_simple(2, BSTR("Not enough room to edit here"));
    edbuf_open();
    if (ed_file) {
        int8_t h = ed_fopen('r');
        if (h >= 0) {
            edit_load(h);
            hal_fclose(h);
        }
    } else {
        con_output = CON_TO_EDITOR;   /* the REPL puts it back after an error */
        edit_fill(x);
        con_output = -1;
    }

    if (!edit_room())
        err_simple(2, BSTR("Too much to edit"));
    edit_start();
run:
    for (;;) {
        uint8_t r = edit_run(msg);
        if (r == ED_QUIT) {
            hal_stop_key();   /* forget the STOP that cancelled */
            return NIL;
        }
        if (r != ED_SAVE)   /* F1, F7, F8: EDIT runs EDIT.Fn, then .EDLINES */
            return num_from_i32(r);
        edit_rewind();
        jmp_buf outer;
        uint8_t outer_bank = err_bank;
        uint8_t depth = gc_protect_depth();
        uint16_t sp0 = sp;   /* the reader keeps unfinished lists there */
        memcpy(outer, err_jmp, sizeof outer);
        if (setjmp(err_jmp)) {   /* a mistake in the text: show it there */
            memcpy(err_jmp, outer, sizeof outer);
            err_bank = outer_bank;
            gc_protect_restore(depth);
            sp = sp0;
            src_lb = NULL;   /* pointed into define_procedure's frame */
            to_name = NIL;
            msg = err_msg;
            continue;
        }
        err_bank = mem_bank_get();
        if (ed_file) {   /* write the text back (an error shows in the editor) */
            memcpy(txt_b, ed_fname, sizeof ed_fname);
            write_room(txt_b, edit_size());   /* the file kept if it won't fit */
            int8_t h = ed_fopen('w');
            if (h < 0)
                err_cant_open(txt_b);
            bool ok = edit_save(h);
            uint8_t r = hal_fclose(h);
            write_report_text(ok || r ? r : HAL_WERR, txt_b);
        }
        load_verbose = false;   /* the editor's text: nothing to report */
        obj run = read_file(IN_EDITOR, 1, "");
        memcpy(err_jmp, outer, sizeof outer);
        err_bank = outer_bank;
        return run;
    }
}

/* ---- READLIST / READWORD ----------------------------------------------
   One line from the keyboard (or the test file): READLIST outputs it as
   a list (brackets make sublists, nothing is run), READWORD as a single
   word, spaces and all. At the end of input, READLIST outputs the empty
   word, as UCBLogo does. The REPL's line buffer is free while a program
   runs, so they share it. */
/* READLIST, READWORD, READCHAR(S) and KEYP read the file SETREAD chose
   (streams.c stream_reader), else what the REPL reads: the keyboard, or
   the test file. READLIST reads with the REPL's own line reading (a list
   can span lines), pointed at the file for the time being. */
static int read_input_line(void)
{
    return stream_reader >= 0 ? hal_freadline(stream_reader, line, LINE_MAX - 1)
                              : get_line();
}


BANKED_ENTRY obj p_readlist(void)
{
    obj out;
    int8_t outer = in_file;
    uint16_t outer_line = file_line;
    if (stream_reader >= 0) {
        in_file = stream_reader;   /* the REPL resets it after an error */
        file_line = 0;             /* a stream's lines aren't counted */
    }
    bool got = read_instruction("", &out, true);
    in_file = outer;
    file_line = outer_line;
    if (!got)
        return word_from_text("", 0);
    return out;
}

/* READWORD: a backslash makes the next character an ordinary one and
   goes ("a\ b" -> "a b"; bars stay), as in UCBLogo; READRAWLINE keeps
   the line as it is */
static obj read_word_line(bool raw)
{
    int n = read_input_line();
    if (n < 0)
        return NIL;   /* end of input: [] */
    bool cut = n & HAL_LONG;
    n &= ~HAL_LONG;
    int k = 0;
    for (int i = 0; i < n; ++i) {
        if (!raw && line[i] == '\\' && i + 1 < n)
            ++i;
        line[k++] = line[i];
    }
    if (k > WORD_MAX || cut) {   /* never cut short silently */
        err_too_long(0, TOO_LONG_WORD);
        err_throw();
    }
    return intern(line, (uint8_t)k);
}

BANKED_ENTRY obj p_readword(void) { return read_word_line(false); }
BANKED_ENTRY obj p_readrawline(void) { return read_word_line(true); }

/* ---- ERROR -----------------------------------------------------------
   The error just caught, as UCBLogo describes it: [code message
   procedure line]. The message is one word, spaces and all; the
   procedure is where the error happened ([] at top level), the line the
   one running in it (error.c err_line), as a list of its words. */
static obj error_list(void)
{
    uint8_t n = (uint8_t)strlen(err_msg);
    obj where = NIL;
    if (n > err_base + 5)   /* "  in <procedure>" */
        where = word_from_text(err_msg + err_base + 5, (uint8_t)(n - err_base - 5));
    PROTECT(where);
    obj msg = word_from_text(err_msg, err_base);
    PROTECT(msg);
    obj l = cons(err_line, NIL);
    PROTECT(l);
    l = cons(where, l);
    l = cons(msg, l);
    l = cons(mkfix(err_code), l);
    UNPROTECT(3);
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
    con_puts(BSTR("X16 Logo 0.3 - "));
    con_putu(heap_free());
    con_puts(BSTR(" nodes free\n"));
}

/* ERRACT: the list to run after an error, if the variable has one and
   it isn't running already (its K_ERRACT frame below), else NIL */
static uint16_t erract_at
#if defined(HAL_X16)
    __attribute__((section(".bank7.data")))   /* not resident RAM */
#endif
    ;

static obj erract_list(void)
{
    if (erract_at && erract_at < sp && sget(erract_at) == K_ERRACT)
        return NIL;
    obj v = node_a(word_bind(intern_cstr(BSTR("erract"))));
    return is_list(v) ? v : NIL;   /* UNBOUND (no value) is not a list */
}

/* SETPREFIX: a folder that file names given to OPENREAD, LOAD, SAVE,
   DRIBBLE ... are taken in (table.c file_name_arg), "" for none */
static char prefix[HAL_NAME_MAX + 1]
#if defined(HAL_X16)
    __attribute__((section(".bank7.data")))   /* not resident RAM */
#endif
    ;

/* name (txt_b) in the prefix's folder, unless it starts with / */
BANKED_ENTRY void prefix_apply_impl(char *name)
{
    uint8_t p = (uint8_t)strlen(prefix), n = (uint8_t)strlen(name);
    if (p == 0 || name[0] == '/')
        return;
    if (p + 1 + n > HAL_NAME_MAX)
        err_cant_open(name);
    for (uint8_t i = n + 1; i--;)   /* not memmove: that would be resident */
        name[p + 1 + i] = name[i];
    for (uint8_t i = 0; i < p; ++i)
        name[i] = prefix[i];
    name[p] = '/';
}

obj p_setprefix(void)
{
    obj x = pargs[0];
    uint8_t n = 0;
    if (x != NIL) {
        if (!is_wordlike(x))
            err_bad_input(x);
        n = obj_text(x, txt_a);
        while (n && txt_a[n - 1] == '/')   /* "games/" is "games" */
            --n;
        if (n > HAL_NAME_MAX - 2)
            err_bad_input(x);
    }
    memcpy(prefix, txt_a, n);
    prefix[n] = 0;
    return NOVALUE;
}

obj p_prefix(void)
{
    uint8_t n = (uint8_t)strlen(prefix);
    memcpy(txt_a, prefix, n);   /* intern reads it from resident RAM */
    return n ? intern(txt_a, n) : NIL;
}

BANKED_ENTRY void repl_run_impl(void)
{
    interactive = con_interactive();
    logo_quit = false;
    start_vars();   /* LOGOVERSION, CASEIGNOREDP (startvars.c) */
    if (interactive)
        banner();

    /* errors longjmp back here; this bank must be mapped when they do */
    err_bank = mem_bank_get();
    /* static: an error longjmps back into this loop, after which a local
       changed since setjmp has no reliable value */
    static bool started
#if defined(HAL_X16)
        __attribute__((section(".bank7.data")))   /* not resident RAM */
#endif
        ;
    started = false;
    for (;;) {
        if (setjmp(err_jmp)) {
            /* error: message is in err_msg. Inside CATCH "ERROR the
               program carries on after the CATCH; otherwise unwind and
               report it. */
            gc_protect_restore(0);
            src_lb = NULL;   /* an error inside TO ... END */
            to_name = NIL;
            in_file = -1;    /* or inside READLIST from a file */
            con_more_end();               /* the message isn't paged */
            int8_t writer = con_output;   /* the message goes to the */
            con_output = -1;              /* screen; SETWRITE stays   */
            if (writer == CON_TO_EDITOR)  /* (not EDIT's filling)     */
                writer = -1;
            if (err_catchable && eval_catch_error()) {
                con_output = writer;   /* nothing to report */
                err_last = error_list();
                eval_resume();
            } else {
                /* ERRACT (UCBLogo): after the message, run its list on
                   the stack as the error left it, so [PAUSE] pauses in
                   the procedure that went wrong; the error finishes when
                   it is done (below, at the prompt). Not after "Out of
                   space" (code 1): looking ERRACT up may need a node,
                   and failing again would come straight back here */
                obj act = err_catchable && err_code != 1 ? erract_list() : NIL;
                if (act == NIL)
                    eval_reset();
                err_last = NIL;   /* ERROR: only caught errors */
                if (err_msg[0]) {   /* THROW "TOPLEVEL: nothing */
                    pause_op(ERR_KEEP);   /* for LASTERROR */
                    con_puts(err_msg);
                    con_putc('\n');
                    if (err_line != NIL) {   /* the line, as UCBLogo */
                        print_obj(err_line, true, (putc_fn)con_putc);
                        con_putc('\n');
                    }
                }
                con_output = writer;
                if (act != NIL) {
                    spush(stack_enc(pause_at));
                    spush(K_ERRACT);
                    erract_at = sp - 1;
                    eval_line(act);   /* back here at once if it pauses */
                }
            }
        }
        if (logo_quit)
            break;
        if (sp && sget(sp - 1) == K_ERRACT) {   /* ERRACT done: finish */
            pause_at = stack_dec(sget(sp - 2)); /* the error: to the top */
            sp -= 2;                            /* or the pause it was in */
            eval_reset();
        }
        obj toks;
        if (!started) {
            /* STARTUP.LG next to LOGO.PRG: (LOAD "STARTUP.LG "QUIET)
               before the first prompt, so a session starts with its
               procedures and settings (and its STARTUP list run). An
               error in it is reported and the prompt comes as usual. */
            started = true;
            /* names in this bank are copied first: the file and reader
               code run with their own banks mapped */
            memcpy(txt_b, BSTR("STARTUP.LG"), 11);
            int8_t h = hal_fopen(txt_b, 'r');
            if (h >= 0) {
                hal_fclose(h);
                const char *cmd = BSTR("(load \"STARTUP.LG \"quiet)");
                uint8_t n = (uint8_t)strlen(cmd);
                memcpy(txt_a, cmd, n);
                reader_parse(txt_a, n, false, &toks);
                eval_line(toks);
                continue;
            }
        }
        con_more_end();   /* MORE pages up to the next prompt */
        poly_on = false;  /* FILLED stopped by an error or STOP */
        poly_pts = NIL;
        /* in a PAUSE (core/debug.c) the stack holds its frame, and the
           prompt is the paused procedure's name: "fact? " */
        const char *prompt = BSTR("? ");
        static char pprompt[24]
#if defined(HAL_X16)
            __attribute__((section(".bank7.data")))   /* not resident RAM */
#endif
            ;
        pause_at = sp ? sp - 1 : 0;
        if (pause_at) {
            obj p = sget(pause_at - 2);
            if (p != NIL) {
                uint8_t n = word_text(node_a(p), txt_a);
                if (n > sizeof pprompt - 3)
                    n = sizeof pprompt - 3;
                memcpy(pprompt, txt_a, n);
                pprompt[n] = '?';
                pprompt[n + 1] = ' ';
                pprompt[n + 2] = 0;
                prompt = pprompt;
            }
        }
        if (!read_instruction(prompt, &toks, false))
            break;
        if (toks == NIL)
            continue;
        obj first = car(toks);
        if (is_to_word(first)) {
            define_procedure(toks);
            continue;
        }
        eval_line(toks);
    }
}
