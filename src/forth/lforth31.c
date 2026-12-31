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

/* an array input as a cell: a FORTHARRAY's cells' address (for an
   array of FORTHARRAY rows, as FORTHARRAY [r c] makes, the first row's,
   which is where the whole block starts), else the array itself, its
   handle, for ITEM@ and the rest (trial) */
static uint16_t lf_array_arg(obj x)
{
    for (obj y = x;;) {
        if (node_extra(y) & AF_CELLS)
            return (uint16_t)(0xA000u + (node_c(y) & 0x7FFFu));
        if (array_len(y) == 0)
            return x;
        y = array_item(y, 0);
        if (!is_array(y))
            return x;
    }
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
            v = (int16_t)lf_array_arg(x);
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

/* ---- FORTHARRAY (trial, 2026-12-31: docs/FORTH.md, "A2") -----------

   FORTHARRAY n, FORTHARRAY [r c], FORTHARRAY [d1 d2 d3], and (FORTHARRAY
   dims origin): an array whose members are cells side by side in
   Forth's data space (taken as ALLOT takes it, all 0 to start), row
   after row, for Forth to use with @ and ! at full speed. Logo's ITEM,
   SETITEM, MDITEM, MDSETITEM, SHOW ... work on it as on any array
   (prims/array.c reads and writes the cells); its members can only be
   whole numbers from -32768 to 32767. For more than one dimension the
   rows are FORTHARRAYs held in an ordinary array. Given to a Forth
   word, it is the cells' address (lf_run). FORTHFREE gives the room
   back (lf_free_b, below); so does a MARKER made before it, but an
   array whose room a MARKER gave back must not be used again. */

/* ---- the room: FORTHARRAY's and FORTHFREE's ------------------------

   The ranges FORTHFREE gave back, none touching another (lf_give joins
   them), in no order, kept in bank 31's own data so they cost no
   resident RAM. FORTHARRAY takes the first that is big enough
   (lf_take), else room at HERE as ALLOT takes it. HERE never comes
   down: a MARKER made after an array puts HERE back to where it was
   then, which would be inside room given out again since. A MARKER can
   take HERE below ranges here instead: lf_trim forgets what is at or
   above HERE before each use. */
#define LF_HOLES 16
#define LF_DATA __attribute__((section(".fhdr.data")))
static uint16_t lf_hat[LF_HOLES] LF_DATA = {0}, lf_hlen[LF_HOLES] LF_DATA = {0};   /* address, bytes */
static uint8_t lf_nholes LF_DATA = 0;
/* (noinline: each once, not again in every caller) */
#define LF_ONCE __attribute__((noinline))

/* range i forgotten (the last one takes its place) */
LF_ONCE static void lf_drop(uint8_t i)
{
    --lf_nholes;
    lf_hat[i] = lf_hat[lf_nholes];
    lf_hlen[i] = lf_hlen[lf_nholes];
}

/* forget what a MARKER took back, and cut a range that reaches past
   it (dp is HERE: Forth inside Logo has no FAST, so data space is the
   only place in use) */
LF_ONCE static void lf_trim(void)
{
    for (uint8_t i = lf_nholes; i--;) {
        if (lf_hat[i] >= dp)
            lf_drop(i);
        else if ((uint16_t)(lf_hat[i] + lf_hlen[i]) > dp)
            lf_hlen[i] = (uint16_t)(dp - lf_hat[i]);
    }
}

/* len bytes from a range given back, their address; 0 if none is big
   enough */
LF_ONCE static uint16_t lf_take(uint16_t len)
{
    for (uint8_t i = 0; i < lf_nholes; ++i) {
        if (lf_hlen[i] >= len) {
            uint16_t at = lf_hat[i];
            lf_hat[i] = (uint16_t)(at + len);
            if (!(lf_hlen[i] = (uint16_t)(lf_hlen[i] - len)))
                lf_drop(i);
            return at;
        }
    }
    return 0;
}

/* len bytes at at given back: a range it touches is taken out and
   joined to it, again until none touches, and the whole put in. With
   the table full it is lost (16 ranges, none touching another: not met
   in practice). */
LF_ONCE static void lf_give(uint16_t at, uint16_t len)
{
    for (uint8_t i = 0; i < lf_nholes;) {
        uint16_t h = lf_hat[i];
        if ((uint16_t)(h + lf_hlen[i]) == at || (uint16_t)(at + len) == h) {
            if (h < at)
                at = h;
            len = (uint16_t)(len + lf_hlen[i]);
            lf_drop(i);
            i = 0;
        } else {
            ++i;
        }
    }
    if (len && lf_nholes < LF_HOLES) {
        lf_hat[lf_nholes] = at;
        lf_hlen[lf_nholes++] = len;
    }
}

/* the array for dims (and its rows), over the cells from *at */
static obj lf_cells(obj dims, int16_t origin, uint16_t *at)
{
    uint16_t n = (uint16_t)fixval(car(dims));
    if (cdr(dims) == NIL) {
        obj a = node_new_data(T_ARRAY, n, mkfix(origin));
        node_set_extra(a, AF_CELLS);
        node_set_c(a, (obj)(0x8000u | (uint16_t)(*at - 0xA000u)));
        *at = (uint16_t)(*at + 2u * n);
        return a;
    }
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (uint16_t i = 0; i < n; ++i)
        lb_add(&lb, lf_cells(cdr(dims), origin, at));
    obj a = list_to_array(lb.head, origin);
    UNPROTECT(1);
    return a;
}

static uint16_t lf_allot(uint16_t bytes);

BANKED_ENTRY obj lf_array_b(void)
{
    lf_start();
    obj dims = pargs[0];
    if (!is_list(dims))
        dims = cons(dims, NIL);
    PROTECT(dims);
    uint16_t total = 1;
    uint8_t depth = 0;
    for (obj d = dims; d != NIL; d = cdr(d)) {
        obj x = car(d);
        if (!IS_FIX(x) || fixval(x) < 1 || ++depth > 3 ||
            (uint32_t)total * (uint16_t)fixval(x) > 12288u)   /* 24 KB of cells */
            err_bad_input(pargs[0]);
        total = (uint16_t)(total * (uint16_t)fixval(x));
    }
    if (!depth)
        err_bad_input(pargs[0]);
    int16_t origin = 1;
    if (pargc > 1) {
        int32_t o = arg_int(1);
        if (o < FIX_MIN || o > FIX_MAX)
            err_bad_input(pargs[1]);
        origin = (int16_t)o;
    }
    /* the room: a range FORTHFREE gave back, else at HERE */
    uint16_t bytes = (uint16_t)(2u * total);
    lf_trim();
    uint16_t at = lf_take(bytes);
    if (!at)
        at = lf_allot(bytes);
    for (uint16_t k = 0; k < 2u * total; ++k)
        d_poke((uint16_t)(at + k), 0);
    obj a = lf_cells(dims, origin, &at);
    UNPROTECT(1);
    lf_ran();
    return a;
}

/* bytes at HERE, as ALLOT takes them (hdr18.c data_take_b's test, but
   Logo's error, not f_abort, which is only for code under f_guard);
   their address */
static uint16_t lf_allot(uint16_t bytes)
{
    uint16_t at = dp;
    if ((uint32_t)dp + bytes > DATA_TOP) {
        f_err = ERR_DATAFULL;   /* (on_error's message: f_abort sets it) */
        lf_failed(ERR_DATAFULL);
    }
    dp = (uint16_t)(dp + bytes);
    return at;
}

/* FORTHFREE array: a FORTHARRAY's room given back (lf_give), and the
   array, and each one inside it, made empty, {}: the header is what
   every name holding the array holds, so none can reach the room any
   more, and freeing it again is an error, as {} isn't FORTHARRAY's.
   Its rows can be freed one at a time (each is a FORTHARRAY in an
   ordinary array). A Forth word that kept the cells' address can still
   use it: that is Forth's to get right, as after FREE. */

/* a FORTHARRAY, or an array of them or of arrays of them, 3 levels at
   most; one already freed, {}, only inside another: 1 if a is one,
   else 0. With give, a (checked so first) given back and emptied: an
   ordinary array of length 0 (no tree: c NIL), its origin kept. One
   routine for both, as bank 31 is short of room. */
LF_ONCE static bool lf_empty(obj a, uint8_t level, bool give)
{
    if (!is_array(a) || level > 3)
        return false;
    uint16_t n = array_len(a);
    if (node_extra(a) & AF_CELLS) {
        if (give)
            lf_give((uint16_t)(0xA000u + (node_c(a) & 0x7FFFu)), (uint16_t)(2u * n));
    } else {
        if (!n && !level)
            return false;
        for (uint16_t i = 0; i < n; ++i)
            if (!lf_empty(array_item(a, i), (uint8_t)(level + 1), give))
                return false;
    }
    if (give) {
        node_set_extra(a, 0);
        node_set_a(a, 0);
        node_set_c(a, NIL);
    }
    return true;
}

BANKED_ENTRY obj lf_free_b(void)
{
    lf_start();
    if (!lf_empty(pargs[0], 0, false))
        err_bad_input(pargs[0]);
    lf_trim();   /* (first: the table must hold nothing above HERE) */
    lf_empty(pargs[0], 0, true);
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

