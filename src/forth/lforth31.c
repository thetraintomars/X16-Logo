/* lforth31.c — FORTH, FORTHDEFINE, FORTHCALL: X16 Logo's ways into
   Forth's core (phase 4, 2026-12-30; built only with make LOGO_FORTH=1).
   In Forth's bank 31 (SYS18_BANK), entered through lforth.c's stubs:
   lf_op for the primitives, lf_fast for the parser (parse.c). */
#if defined(HAL_X16)
#pragma clang section text = ".fhdr.text" rodata = ".fhdr.rodata"
#endif
#define FORTH_IN_LOGO 1
#include <stdbool.h>
#include <stdint.h>

#include "core/bank.h" /* (before forth.h: it includes x16-kit/banks after its BANK_GET) */
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/obj.h"
#include "core/parse.h"
#include "core/printer.h"
#include "core/stack.h"
#include "core/word.h"
#include "forth.h"
#undef fm_chosen /* (hal.h's macro; fsys.h's variable: see lforth.c) */
#include "fsys.h"
#include "console.h"
#include "gfx.h"
#include "hal/hal.h"
#include "lforth.h"

uint8_t gfx_read_far(int16_t x, int16_t y);   /* core/far.c */
#include "prims/prims.h"

extern bool lf_to_err;   /* lforth.c f_putc: Forth's printing into Logo's error */
static uint16_t lf_line; /* FORTHLOAD: the line of lf_file in tib */
static obj lf_fname;     /* and the file's name, as given (pargs[0]) */

/* ---- FORTH, FORTHDEFINE, FORTHCALL ---------------------------------

   FORTH "text (or [list], as PRINT shows it without its brackets)
   interprets the text. FORTHDEFINE "name n makes a Logo procedure of n
   inputs that runs the Forth word of that name: its inputs go onto
   Forth's data stack as cells (whole numbers -32768 to 65535), and what
   the word leaves is its output: nothing, a number (the cell, signed),
   or for two or more cells a list of them, the deepest first. The
   procedure is
       to name :a :b ...
       (forthcall "name :a :b ...)
   made with PF_RUN, so its body's value is its output, as for a
   template (eval.c), and buried, like a primitive (SAVE leaves it out:
   a new session loads the Forth words again, then defines them again).
   APPLY and the rest run that body, FORTHCALL finding the word by name
   each time; a call written in a procedure or line is parsed straight
   to "{forth with the word's xt (parse.c, lf_fast below): about twice
   a primitive's call (0.74 ms for DUP *, ABS 0.39; going through a Logo
   procedure would add 1 ms). Parsed trees hold xts, so whenever Forth's dictionary changes
   (a word defined, MARKER), defgen goes up and everything is parsed
   again, finding the xts afresh (lf_ran). Forth's errors are Logo's
   (lf_failed): "Forth: Stack empty  in fly", caught by CATCH "ERROR;
   but the STOP key in a Forth word is Logo's own "Stopping...". */
static bool started;
static uint16_t lf_nw, lf_cp;   /* nwords and cp after Forth last ran */
obj lf_xtprim;                  /* "{forth's procref, for parse.c */

#define LF_INPUTS 16   /* the most inputs a Forth word is given */

static void lf_start(void)
{
    if (started)
        return;
    bank_init(); /* (nothing yet: above) */
    f_dsp = DSP0;
    init_far();
    forth_stop_on();   /* the STOP key in Forth's loops (resident.s r_keyhdl;
                          off again at Logo's end: hal_shutdown) */
    lf_xtprim = word_proc(intern_cstr(BSTR("{forth")));
    lf_nw = nwords;
    lf_cp = cp;
    started = true;
}

/* after Forth ran: parse everything again if its dictionary changed */
static void lf_ran(void)
{
    if (nwords != lf_nw || cp != lf_cp) {
        lf_nw = nwords;
        lf_cp = cp;
        defgen = (uint16_t)((defgen + 1) & 0x3FFF);
    }
}

/* FORTHLOAD's file closed, if one is open; in a message being built,
   where in it the error was */
static void lf_close(bool say)
{
    if (lf_file < 0)
        return;
    if (say) {
        err_str(BSTR(", line "));
        err_obj(mkfix((int16_t)lf_line));
        err_str(BSTR(" of "));
        err_obj(lf_fname);
    }
    hal_fclose(lf_file);
    lf_file = -1;
}

/* Forth stopped with error e: Forth's message (on_error, which also
   puts Forth back in order: STATE, the stacks) as a Logo error */
__attribute__((noreturn)) static void lf_failed(uint8_t e)
{
    lf_ran();
    err_begin();
    err_str(BSTR("Forth: "));
    lf_to_err = true;
    on_error_far();
    lf_to_err = false;
    if (e == ERR_STOP) {   /* Logo's own stop: sounds, WHEN handlers ... */
        lf_close(false);
        err_stopped();
    }
    if (e == ERR_ABORT)
        err_str(BSTR("ABORT"));
    else if (e == ERR_QUIT)
        err_str(BSTR("QUIT"));
    lf_close(true);
    err_throw();
}

/* the name of the word whose xt is xt, as a Logo word (for messages:
   the headers searched, newest first) */
static obj lf_name_of(uint16_t xt)
{
    for (uint16_t i = nwords; i-- > 0;) {
        hdr_get(i);
        if (hd.xt == xt) {
            uint8_t n = hdr_name(i);
            if (n)
                return intern(hname, n);
        }
    }
    return intern_cstr(BSTR("?"));
}

/* "Forth: <name> <text>" (the Forth word, by who, a Logo word, or if
   who is NIL by xt) */
__attribute__((noreturn)) static void lf_say(uint16_t xt, obj who, const char *text, obj x)
{
    f_dsp = DSP0;
    if (who == NIL)
        who = lf_name_of(xt);
    PROTECT(who);
    err_begin();
    err_str(BSTR("Forth: "));
    err_obj(who);
    err_str(text);
    if (x != NIL) {
        err_obj(x);
        err_str(BSTR(" as input"));
    }
    err_throw();
}

/* the xt of the Forth word called w (a Logo word), or -1 */
static int32_t lf_find(obj w)
{
    if (!is_word(w) || IS_FIX(w))
        return -1;
    uint8_t n = word_text(w, txt_b);
    if (find(txt_b, n) < 0)
        return -1;
    return hd.xt;
}

/* run xt on pargs[from..pargc-1]; who names it in messages (NIL: found
   by xt, only if there is one) */
static obj lf_run(uint16_t xt, uint8_t from, obj who)
{
    uint8_t d0 = f_dsp;
    forth_stop_clear();   /* (a STOP before now was Logo's) */
    if (pargc - from > LF_INPUTS)
        lf_say(xt, who, BSTR(" was given too many inputs"), NIL);
    for (uint8_t i = from; i < pargc; ++i) {
        obj x = pargs[i];
        int16_t v;
        if (IS_FIX(x)) {
            v = fixval(x);
        } else if (is_array(x)) {
            v = (int16_t)x;   /* the array itself, for ITEM@ and the rest */
        } else {
            num nv;
            int32_t w;
            if (!num_of(x, &nv) || !num_to_int(&nv, &w) || w < -32768 || w > 65535)
                lf_say(xt, who, BSTR(" doesn't like "), x);
            v = (int16_t)w;
        }
        uint8_t s = f_dsp - 2;
        if (s < DS_LOW)
            lf_failed(ERR_DSOVER);
        DS_CELL(s) = (uint16_t)v;
        f_dsp = s;
    }
    uint8_t e = forth_execute(xt);
    if (e)
        lf_failed(e);
    lf_ran();
    if (f_dsp > d0)
        lf_say(xt, who, BSTR(" took more from the stack than it was given"), NIL);
    uint8_t k = (uint8_t)((d0 - f_dsp) >> 1);
    obj out = NOVALUE;
    if (k == 1) {
        int16_t v = (int16_t)DS_CELL(f_dsp);
        out = v >= FIX_MIN && v <= FIX_MAX ? mkfix(v) : num_from_i32(v);
    } else if (k > 1) {
        out = NIL;
        PROTECT(out);
        for (uint8_t i = 0; i < k; ++i) {
            obj v = num_from_i32((int16_t)DS_CELL((uint8_t)(f_dsp + 2 * i)));
            out = cons(v, out);
        }
        UNPROTECT(1);
    }
    f_dsp = d0;
    return out;
}

/* FORTHCALL "name inputs...: the word found by name */
static obj lf_call(void)
{
    lf_start();
    obj w = pargs[0];
    int32_t xt = lf_find(w);
    if (xt < 0)
        lf_say(0, w, BSTR(" isn't defined"), NIL);
    return lf_run((uint16_t)xt, 1, w);
}

/* "{forth xt inputs...: a parsed call (lf_fast); xt a fixnum. Inside
   Logo Forth has NDICT (4) code banks, so an xt (bank - DICT0) * 8192 +
   offset fits in a fixnum's 15 bits. */
_Static_assert(NDICT <= 4, "an xt must fit in a fixnum (lf_fast)");
static obj lf_xt(void)
{
    return lf_run((uint16_t)fixval(pargs[0]) & 0x7FFFu, 1, NIL);
}

/* FORTHDEFINE "name n */
static obj lf_define(void)
{
    lf_start();
    obj name = pargs[0];
    if (!is_word(name) || IS_FIX(name) || num_is_number_obj(name))
        err_bad_input(name);
    int32_t n;
    if (is_list(pargs[1])) {
        /* a list of the inputs' kinds (trial: number and array; FORTHCALL
           passes each by what it is, so the kinds count them and are
           checked, no more) */
        obj num = intern_cstr(BSTR("number")), arr = intern_cstr(BSTR("array"));
        n = 0;
        for (obj k = pargs[1]; k != NIL; k = cdr(k)) {
            obj c = is_word(car(k)) ? word_canon(car(k)) : NIL;
            if (c != num && c != arr)
                err_bad_input(car(k));
            ++n;
        }
    } else {
        n = arg_int(1);
    }
    if (n < 0 || n > LF_INPUTS)
        err_bad_input(pargs[1]);
    if (lf_find(name) < 0)
        lf_say(0, name, BSTR(" isn't defined"), NIL);
    /* the inputs :a :b ..., and the line ( forthcall "name :a :b ... ) */
    lbuild fl, ll;
    lb_init(&fl);
    PROTECT(fl.head);
    lb_init(&ll);
    PROTECT(ll.head);
    char t[2];
    t[0] = ':';
    for (uint8_t i = 0; i < (uint8_t)n; ++i) {
        t[1] = (char)('a' + i);
        lb_add(&fl, intern(t, 2));
    }
    lb_add(&ll, w_lparen);
    lb_add(&ll, intern_cstr(BSTR("forthcall")));
    uint8_t len = word_text(name, txt_b + 1);
    txt_b[0] = '"';
    lb_add(&ll, intern(txt_b, (uint8_t)(len + 1)));
    for (obj f = fl.head; f != NIL; f = cdr(f))
        lb_add(&ll, car(f));
    lb_add(&ll, w_rparen);
    obj lines = cons(ll.head, NIL);
    PROTECT(lines);
    proc_define(name, fl.head, lines, PF_RUN);
    UNPROTECT(3);
    obj c = word_canon(name);
    node_set_extra(c, (uint8_t)(node_extra(c) | WF_BURIED));
    return NOVALUE;
}

/* parse.c, for a call of a PF_RUN procedure p with inputs args: if p is
   FORTHDEFINE's (its one line ( forthcall "name ... )) and the word is
   there, args with its xt in front, for a call of "{forth; else
   NIL, and the call stays a call of p */
BANKED_ENTRY obj lf_fast_b(obj p, obj args)
{
    if (!started)
        return NIL;
    obj l = proc_lines(p);
    if (!is_cons(l) || cdr(l) != NIL)
        return NIL;
    l = car(l);
    if (!is_cons(l) || car(l) != w_lparen)
        return NIL;
    l = cdr(l);
    if (!is_cons(l) || !is_word(car(l)) || word_canon(car(l)) != intern_cstr(BSTR("forthcall")))
        return NIL;
    l = cdr(l);
    obj q = is_cons(l) ? car(l) : NIL;
    if (!is_word(q) || IS_FIX(q) || !(node_extra(q) & WF_QUOTE))
        return NIL;
    obj name = node_c(q);
    int32_t xt = lf_find(name);
    if (xt < 0)
        return NIL;
    obj k = node_new(T_TCONST, mkfix((int16_t)xt), NIL, NIL);
    PROTECT(k);
    k = cons(k, args);
    UNPROTECT(1);
    return k;
}

/* FORTH "text, FORTH [list] */
static obj lf_forth(void)
{
    lf_start();
    lf_n = 0;
    print_obj(pargs[0], 0, lf_put);
    if (lf_n > TIBMAX)
        err_simple(7, BSTR("FORTH's text is too long (160 characters at most)"));
    forth_stop_clear();
    tlen = lf_n;
    tin = 0;
    src_id = 0;
    uint8_t e = f_guard(interp_line);
    if (e)
        lf_failed(e);
    lf_ran();
    return NOVALUE;
}

/* the next line of FORTHLOAD's file into tib; 0 at its end, 2 if it
   was too long and is cut (lf_load says so; REFILL inside a word, through
   lforth.c forth_read_line, takes it cut) */
BANKED_ENTRY uint8_t lf_read_b(void)
{
    int r = hal_freadline(lf_file, tib, TIBMAX);
    tin = 0;
    if (r < 0) {
        tlen = 0;
        return 0;
    }
    tlen = (uint8_t)(r & ~HAL_LONG);
    ++lf_line;
    return r & HAL_LONG ? 2 : 1;
}

/* FORTHLOAD "file: Forth's source, a line at a time, as if typed */
static obj lf_load(void)
{
    lf_start();
    if (lf_file >= 0)
        err_simple(7, BSTR("FORTHLOAD is already reading a file"));
    char *name = file_name_arg(0);
    int8_t h = hal_fopen(name, 'r');
    if (h < 0)
        err_cant_open(name);
    lf_file = h;
    lf_fname = pargs[0];
    lf_line = 0;
    src_id = 0;
    forth_stop_clear();
    uint8_t r;
    while ((r = lf_read_b()) != 0) {
        if (r == 2) {
            err_begin();
            err_str(BSTR("Forth: the line is too long (159 characters at most)"));
            lf_close(true);
            err_throw();
        }
        uint8_t e = f_guard(interp_line);
        if (e)
            lf_failed(e);
    }
    lf_close(false);
    lf_ran();
    return NOVALUE;
}

/* ---- Logo's arrays from Forth (trial, 2026-12-31: branch
   try-forth-arrays; docs/FORTH.md, "Proposal: arrays ...", way 1) ----

   A Logo array given to a Forth word arrives as one cell, its handle
   (lf_run). ITEM@ ( arr i -- x ), ITEM! ( x arr i -- ), ITEMS ( arr --
   n ), 2ITEM@ ( arr i j -- x ), 2ITEM! ( x arr i j -- ), 3ITEM@ ( arr i
   j k -- x ), 3ITEM! ( x arr i j k -- ) read and write it where it is,
   so Logo sees every change: by reference. Indexes count from 0,
   whatever the array's origin (Tim). A member must be a whole number
   from -32768 to 32767, or an array (MDARRAY's arrays of arrays: ITEM@
   gives its handle, so ITEM@ chains to any depth; 2ITEM@ and 3ITEM@ do
   two and three levels in one call). The arrays given are pargs, so
   the collector keeps them while the word runs; a handle kept in a
   Forth variable for later may be stale, so every one is checked: a
   node in one of the heap's banks, tagged T_ARRAY. The tree walk is
   prims/array.c's (bank 6 has no room for an entry), through heap.h's
   node functions. */
/* (no table of powers of 3: one the same as array.c's pow3 was merged
   with it by the link-time optimiser, into this bank, and Logo's own
   arrays in bank 6 read garbage; worked out each time instead, la_leaf) */

extern uint8_t heap_banks[32]; /* core/heap.c: 0 past the heap's end */

static obj la_array(uint16_t a)
{
    obj o = (obj)a;
    if (!is_node(o) || heap_banks[(uint8_t)(o >> 10)] == 0 || !is_array(o))
        f_abort(ERR_NOTARRAY);
    return o;
}

/* the node holding member i (0-based) of array a, its slot in *d; with
   make, tree nodes made where there are none (else NIL if none) */
static obj la_leaf(obj a, uint16_t i, uint8_t *d, bool make)
{
    if (i >= array_len(a))
        f_abort(ERR_ITEM);
    uint8_t h = node_extra(a);
    obj parent = a;
    uint8_t pd = 2;   /* the root hangs off the header's c */
    for (;;) {
        obj n;
        if (pd == 0)
            n = node_a(parent);
        else if (pd == 1)
            n = node_b(parent);
        else
            n = node_c(parent);
        if (n == NIL) {
            if (!make)
                return NIL;
            n = node_new(T_AVEC, NIL, NIL, NIL);   /* reachable from a */
            if (pd == 0)
                node_set_a(parent, n);
            else if (pd == 1)
                node_set_b(parent, n);
            else
                node_set_c(parent, n);
        }
        uint16_t p = 1;   /* 3^h members under each slot here */
        for (uint8_t e = h; e; --e)
            p *= 3;
        uint8_t k = 0;
        while (i >= p) {
            i -= p;
            ++k;
        }
        if (h-- == 0) {
            *d = k;
            return n;
        }
        parent = n;
        pd = k;
    }
}

static obj la_get(obj a, uint16_t i)
{
    uint8_t d;
    obj n = la_leaf(a, i, &d, false);
    if (n == NIL)
        return NIL;
    if (d == 0)
        return node_a(n);
    if (d == 1)
        return node_b(n);
    return node_c(n);
}

/* member i of a as a cell: a whole number, or an array's handle */
static uint16_t la_cell(obj a, uint16_t i)
{
    obj m = la_get(a, i);
    if (IS_FIX(m))
        return (uint16_t)fixval(m);
    if (is_array(m))
        return m;
    num nv;
    int32_t w;
    if (m == NIL || !num_of(m, &nv) || !num_to_int(&nv, &w) || w < -32768 || w > 32767)
        f_abort(ERR_ITEM);
    return (uint16_t)w;
}

static void la_put(obj a, uint16_t i, int16_t v)
{
    obj x = v >= FIX_MIN && v <= FIX_MAX ? mkfix(v) : num_from_i32(v);
    PROTECT(x);
    uint8_t d;
    obj n = la_leaf(a, i, &d, true);
    if (d == 0)
        node_set_a(n, x);
    else if (d == 1)
        node_set_b(n, x);
    else
        node_set_c(n, x);
    UNPROTECT(1);
}

/* (no switch, and no tests the compiler turns into a lookup table:
   with LTO their tables go into resident .rodata, which Logo with Forth
   hasn't room for; the word's number says it all, fsys.h) */
static void la_word(uint8_t id)
{
    if (id == X_ITEMSN) {
        push(array_len(la_array(pop())));
        return;
    }
    uint8_t k = (uint8_t)(id - X_ITEMF);   /* 0 ITEM@, 1 ITEM!, 2 2ITEM@ ... */
    bool store = k & 1;
    uint8_t depth = (uint8_t)((k >> 1) + 1);
    uint16_t ix[3];
    for (uint8_t k = depth; k-- > 0;)
        ix[k] = pop();
    obj a = (obj)pop();
    int16_t v = store ? (int16_t)pop() : 0;   /* the number under the array */
    a = la_array(a);
    for (uint8_t k = 0; k + 1 < depth; ++k)
        a = la_array(la_cell(a, ix[k]));
    if (store)
        la_put(a, ix[depth - 1], v);
    else
        push(la_cell(a, ix[depth - 1]));
}

/* the X16 words, the usual way (lforth.c forth_x16_word): as Logo's
   SETPIXEL (prims/draw.c: a text-only screen splits to show the
   drawing; PENREVERSE is the turtle's, so the pixel is set, not XOR'd)
   and PIXEL (but 0 off the screen, as FORTH.PRG's) */
BANKED_ENTRY void lf_x16_b(uint8_t id)
{
    if (id >= XL_FIRST) {   /* (not in the switch: its jump table would be resident) */
        la_word(id);
        return;
    }
    switch (id) {
    case X_SETPIXEL: {
        uint16_t c = pop();
        int16_t y = (int16_t)pop(), x = (int16_t)pop();
        if (c > 255)
            f_abort(ERR_RANGE);
        if (screen_get() == SCREEN_TEXT)
            screen_set(SCREEN_SPLIT);
        gfx_line(x, y, x, y, (uint8_t)c);
        break;
    }
    case X_PIXEL: {
        int16_t y = (int16_t)pop(), x = (int16_t)pop();
        push(gfx_read_far(x, y));
        break;
    }
    default:
        f_abort(ERR_UNDEF);
    }
}

/* the primitives (lforth.c's entries) */
BANKED_ENTRY obj lf_op_b(uint8_t op)
{
    switch (op) {
    case LF_FORTH: return lf_forth();
    case LF_DEFINE: return lf_define();
    case LF_CALL: return lf_call();
    case LF_LOAD: return lf_load();
    default: return lf_xt();
    }
}

/* ---- file names (fsys.h) --------------------------------------------

   Forth's open files' paths, for its file words to open them again, as
   Logo strings (2026-12-31: up to FNAME_MAX, 248, characters each; a
   table of them would want 1.5 KB of resident RAM, which Logo with
   Forth hasn't got); and SETPREFIX's folder, which Forth's file names
   are taken in, as Logo's are (core/prefix.c). Reached from sys5.c
   (bank 30) through lforth.c's stubs. */
obj forth_fname[NFILES]; /* GC roots: core/eval.c */

/* fsys.h's fname_keep (op 0: file h's path, n characters at p),
   fname_get (1: into p) and fname_prefix (2: the folder with its / at
   p; obj_text's NUL lands where the / goes), through one stub */
BANKED_ENTRY uint8_t lf_names_b(uint8_t op, uint8_t h, char *p, uint8_t n)
{
    if (op == 0) {
        forth_fname[h] = str_new(p, n);
        return 0;
    }
    if (op == 1) {
        if (forth_fname[h] == NIL) {
            p[0] = 0;
            return 0;
        }
        return str_copy(forth_fname[h], p);
    }
    if (prefix_word == NIL)
        return 0;
    obj_text(prefix_word, p);
    p[prefix_len] = '/';
    return (uint8_t)(prefix_len + 1);
}
