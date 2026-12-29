/* sys4.c — the Forth prototype's fourth system bank: compiling words
   that define words or parse strings (CONSTANT VARIABLE CREATE DOES> '
   ['] CHAR [CHAR] ." .( S" ABORT" EVALUATE POSTPONE), numbered from
   S4_FIRST. Bank 1 keeps the interpreter, the control structures and
   the peephole. The code-making helpers are bank 1's, reached through
   main.c's b1_* stubs (FAR_STUB): compiling isn't time-critical, and a
   stub is 6 resident bytes. Compiled code reaches these words through
   f_sys, the interpreter through main.c's sys4_far. */
#pragma clang section text = ".bank4.text" rodata = ".bank4.rodata"

#include <cbm.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"

/* bank 1's helpers, by their names there */
#define c8 b1_c8
#define c_lit b1_c_lit
#define c_call b1_c_call
#define pk_clear b1_pk_clear
#define need_name b1_need_name
#define parse_to b1_parse_to
#define code_room b1_code_room
#define undefined b1_undefined
#define c_word b1_c_word

/* opcodes */
#define DEX 0xCA
#define LDA_I 0xA9
#define LDY_I 0xA0
#define STA_ZX 0x95
#define JSR 0x20
#define JMP 0x4C
#define RTS 0x60

/* resident.s: @ and ! on a data-bank address in Y (low) and A */
extern char r_fetch_ya[], r_store_ya[];

static uint16_t xt_of(uint8_t idx, uint16_t a) { return ((uint16_t)idx << 13) | (a & 0x1FFF); }

static void c16(uint16_t w)
{
    c8((uint8_t)w);
    c8((uint8_t)(w >> 8));
}

static void emit(char c) { f_putc((uint8_t)c); } /* (fcon.c: the console) */

static void d_poke16(uint16_t a, uint16_t v)
{
    d_poke(a, (uint8_t)v);
    d_poke(a + 1, (uint8_t)(v >> 8));
}

/* code that calls a word written in C: lda #id / jsr f_sys */
static void c_sys(uint8_t id)
{
    c8(LDA_I);
    c8(id);
    c8(JSR);
    c16((uint16_t)(uintptr_t)f_sys);
}

/* ldy #lo / lda #hi / jsr helper: @ or ! on the data-bank address a */
static void c_ya(uint16_t a, char *helper)
{
    c8(LDY_I);
    c8((uint8_t)a);
    c8(LDA_I);
    c8((uint8_t)(a >> 8));
    c8(JSR);
    c16((uint16_t)(uintptr_t)helper);
}

/* the next name, which must be a word with flag f (VALUE's, DEFER's);
   else error e, with the name */
static void need_word(uint8_t f, uint8_t e)
{
    const char *s;
    uint8_t len = need_name(&s), k;
    if (find(s, len) < 0)
        undefined(s, len);
    if (!(hd.flags & f)) {
        if (len > sizeof err_name - 1)
            len = sizeof err_name - 1;
        for (k = 0; k < len; k++)
            err_name[k] = s[k];
        err_name[len] = 0;
        f_abort(e);
    }
}

/* A word whose code pushes `v`: CONSTANT, VARIABLE, CREATE. Its code
   is the literal (at most 10 bytes) and rts; returns where the rts is.
   CREATE adds DOES_ROOM spare bytes after it: DOES> replaces the rts
   with a jump or far call to its code (sys3.c's do_does). */
#define DOES_ROOM 6
static uint16_t def_lit_word(uint16_t v)
{
    const char *s;
    uint8_t len = need_name(&s);
    uint16_t xt, w;
    cr_word = NO_WORD;
    code_room(10 + 1 + DOES_ROOM);
    xt = xt_of(cp_idx, cp);
    c_lit(v);
    w = cp;
    c8(RTS);
    add_header(s, len, xt, F_LIT, v, 0);
    return w;
}

/* DOES> while compiling: jsr r_does (resident.s), which ends the
   defining word's part when it runs; the DOES> part follows. */
static void c_does(void)
{
    if (cs_n)
        f_abort(ERR_STRUCT);
    pk_clear();
    c8(JSR);
    c16((uint16_t)(uintptr_t)r_does);
}

/* ." .( S" C" and ABORT" : the string up to the next ". Compiling, it
   goes into data space, with code that pushes its address and length,
   then for ." TYPE, for ABORT" (abort"), which tests the flag under
   them; C" keeps the length in the string's first byte and pushes only
   its address. ." and .( typed at the prompt print it; S" puts it in one
   of two buffers at the top of data space (forth.h SBUF_ADDR; Forth
   2012's File word set: at least two), and pushes that. */
static uint8_t sbuf_n;

/* S\" : the string up to the next unescaped ", its escapes (Forth
   2012's \a \b \e \f \l \m \n \q \r \t \v \z \" \\ \xhh) decoded in
   place in tib, which is safe as each one is at least as long as what it
   stands for. \n is a carriage return, the X16's new line. */
static uint8_t hexval(uint8_t c)
{
    c |= 0x20;
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : 0;
}

static uint8_t parse_escaped(const char **s)
{
    static const char from[] = "abefnqrtvz\"\\";
    static const char to[] = {7, 8, 27, 12, 13, 34, 13, 9, 11, 0, 34, 92};
    uint8_t start = (uint8_t)tin, n = 0, k;
    char c;
    while (tin < tlen && (c = tib[tin]) != '"') {
        tin++;
        if (c == '\\' && tin < tlen) {
            c = tib[tin++];
            if (c == 'x' || c == 'X') {
                uint8_t h = tin < tlen ? hexval((uint8_t)tib[tin++]) : 0;
                c = (char)(h << 4 | (tin < tlen ? hexval((uint8_t)tib[tin++]) : 0));
            } else if (c == 'm' || c == 'M') {
                tib[start + n++] = 13; /* CR, then LF */
                c = 10;
            } else if (c == 'l' || c == 'L') {
                c = 10;
            } else {
                for (k = 0; from[k] && from[k] != (char)(c | (c >= 'A' && c <= 'Z' ? 0x20 : 0)); k++)
                    ;
                if (from[k])
                    c = to[k];
            }
        }
        tib[start + n++] = c;
    }
    if (tin < tlen)
        tin++; /* past the closing " */
    *s = &tib[start];
    return n;
}

__attribute__((noinline)) static void string_word(uint8_t id)
{
    const char *s;
    uint8_t len, k;
    if (id == S_SBQUOTE) {
        len = parse_escaped(&s);
        id = S_SQUOTE; /* then just as S" */
    } else {
        len = parse_to(id == S_DOTPAREN ? ')' : '"', &s);
    }
    uint16_t a;
    if (id != S_SQUOTE && (!state || id == S_DOTPAREN)) {
        for (k = 0; k < len; k++)
            emit(s[k]);
        return;
    }
    if (state) {
        uint8_t c = id == S_CQUOTE; /* C": a counted string, its length first */
        a = data_take(len + c);
        if (c)
            d_poke(a, len);
        for (k = 0; k < len; k++)
            d_poke(a + c + k, (uint8_t)s[k]);
        c_lit(a);
        if (c)
            return;
        c_lit(len);
        if (id == S_DOTQ || id == S_ABORTQ)
            c_sys(id == S_DOTQ ? S_TYPE : S_ABORTQ_RT);
        return;
    }
    if (len > SBUF)
        f_abort(ERR_STRLONG);
    sbuf_n ^= 1;
    for (k = 0; k < len; k++)
        d_poke((uint16_t)(SBUF_ADDR(sbuf_n) + k), (uint8_t)s[k]);
    push(SBUF_ADDR(sbuf_n));
    push(len);
}

/* EVALUATE: interpret the string at a (u bytes, in data space or
   ordinary RAM) as if it were a line typed in; then go on with the line
   that called it, kept meanwhile on the C stack. At most TIBMAX - 1
   characters, as it is copied into tib. */
__attribute__((noinline)) static void evaluate(uint16_t a, uint16_t u)
{
    char save[TIBMAX];
    uint8_t save_len = tlen, save_in = (uint8_t)tin, k, r;
    uint16_t save_id, save_addr;
    if (u > TIBMAX - 1)
        f_abort(ERR_STRLONG);
    for (k = 0; k < tlen; k++)
        save[k] = tib[k];
    for (k = 0; k < (uint8_t)u; k++)
        tib[k] = (char)d_peek(a + k);
    tlen = (uint8_t)u;
    save_id = src_id;
    save_addr = src_addr;
    src_id = 0xFFFF; /* SOURCE-ID: a string */
    src_addr = a;
    /* under a frame of its own, so the calling line is put back before
       an error goes on to the next frame out (a CATCH may go on with
       that line) */
    r = f_guard(interp_line);
    for (k = 0; k < save_len; k++)
        tib[k] = save[k];
    tlen = save_len;
    tin = save_in;
    src_id = save_id;
    src_addr = save_addr;
    if (r)
        f_abort(r);
}

/* POSTPONE name: an immediate word's call is compiled, so it runs when
   the definition being compiled does; for any other word, code that
   compiles it then: its header index, and (postpone). */
static void postpone(void)
{
    const char *s;
    uint8_t len = need_name(&s);
    int16_t i = find(s, len);
    if (i < 0)
        undefined(s, len);
    if (hd.flags & F_IMM) {
        c_call(hd.xt);
    } else {
        c_lit((uint16_t)i);
        pk_clear();
        c8(LDA_I);
        c8(S_POSTPONE_RT);
        c8(JSR);
        c16((uint16_t)(uintptr_t)f_sys);
    }
}

/* ---- the String word set -------------------------------------------
   Every byte through d_peek / d_poke, so strings may be in ordinary RAM
   or the data bank. */

/* COMPARE ( a1 u1 a2 u2 -- n ): -1, 0 or 1, case sensitive */
static int8_t compare(uint16_t a1, uint16_t u1, uint16_t a2, uint16_t u2)
{
    for (; u1 && u2; u1--, u2--) {
        uint8_t c1 = d_peek(a1++), c2 = d_peek(a2++);
        if (c1 != c2)
            return c1 < c2 ? -1 : 1;
    }
    return u1 ? 1 : u2 ? -1 : 0;
}

/* REPLACES's names: a list in data space, newest first, each entry
   [link][name length][name][text length][text] (lengths a byte). The
   newest entry for a name wins; MARKER trims the list (sys3.c). */
uint16_t sub_head;

static void replaces(uint16_t ta, uint16_t tn, uint16_t na, uint16_t nn)
{
    uint16_t e, k;
    if (nn > 255 || tn > 255)
        f_abort(ERR_STRLONG);
    e = data_take(4 + nn + tn);
    d_poke16(e, sub_head);
    d_poke(e + 2, (uint8_t)nn);
    for (k = 0; k < nn; k++)
        d_poke(e + 3 + k, d_peek(na + k));
    d_poke(e + 3 + nn, (uint8_t)tn);
    for (k = 0; k < tn; k++)
        d_poke(e + 4 + nn + k, d_peek(ta + k));
    sub_head = e;
}

/* the entry for the name at a (n bytes), or 0. Names match whatever
   their case, as Forth's own names do (the suite's REPL MAC3 then
   %mac3%); COMPARE itself is case sensitive. */
static uint8_t lower(uint8_t c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

static uint16_t sub_find(uint16_t a, uint16_t n)
{
    uint16_t e, k;
    for (e = sub_head; e; e = d_peek16(e)) {
        if (d_peek(e + 2) != n)
            continue;
        for (k = 0; k < n && lower(d_peek(e + 3 + k)) == lower(d_peek(a + k)); k++)
            ;
        if (k == n)
            return e;
    }
    return 0;
}

/* SUBSTITUTE ( a1 u1 a2 u2 -- a2 u3 n ): a1 into the buffer a2 (u2
   long), %% becoming %, and %name% the text REPLACES gave it; n is how
   many names were replaced. A % that doesn't start one (an unknown name,
   or no closing %) is copied, and the scan goes on after it. n is -1 if
   the result doesn't fit, -2 if the two areas overlap. */
static void substitute(void)
{
    uint16_t u2 = pop(), a2 = pop(), u1 = pop(), a1 = pop();
    uint16_t out = 0, i = 0, n = 0;
    if (a1 < a2 + u2 && a2 < a1 + u1) {
        n = 0xFFFE;
        goto done;
    }
    while (i < u1) {
        uint8_t c = d_peek(a1 + i);
        uint16_t from = 0, len = 1;
        if (c == '%' && i + 1 < u1) {
            if (d_peek(a1 + i + 1) == '%') {
                len = 2; /* %% -> % */
            } else {
                uint16_t j = i + 1, e;
                while (j < u1 && d_peek(a1 + j) != '%')
                    j++;
                if (j < u1 && (e = sub_find(a1 + i + 1, j - i - 1)) != 0) {
                    uint8_t nl = d_peek(e + 2);
                    from = e + 4 + nl; /* the text */
                    len = j - i + 1;
                    n++;
                    {
                        uint8_t tl = d_peek(e + 3 + nl), k;
                        if (out + tl > u2) {
                            n = 0xFFFF;
                            goto done;
                        }
                        for (k = 0; k < tl; k++)
                            d_poke(a2 + out++, d_peek(from + k));
                    }
                    i += len;
                    continue;
                }
            }
        }
        if (out >= u2) {
            n = 0xFFFF;
            goto done;
        }
        d_poke(a2 + out++, c);
        i += len;
    }
done:
    push(a2);
    push(out);
    push(n);
}

/* UNESCAPE ( a1 u1 a2 -- a2 u2 ): a1 into a2 with each % doubled */
static void unescape(void)
{
    uint16_t a2 = pop(), u1 = pop(), a1 = pop(), out = 0;
    for (; u1; u1--) {
        uint8_t c = d_peek(a1++);
        if (c == '%')
            d_poke(a2 + out++, c);
        d_poke(a2 + out++, c);
    }
    push(a2);
    push(out);
}

/* SEARCH ( a1 u1 a2 u2 -- a3 u3 flag ): a2 in a1; found, a3 u3 is the
   rest of a1 from it, else a1 u1 */
static void search(void)
{
    uint16_t u2 = pop(), a2 = pop(), u1 = pop(), a1 = pop(), k;
    for (k = 0; u2 <= u1 && k <= u1 - u2; k++)
        if (!compare(a1 + k, u2, a2, u2)) {
            push(a1 + k);
            push(u1 - k);
            push(0xFFFF);
            return;
        }
    push(a1);
    push(u1);
    push(0);
}

BANKED_ENTRY void sys_dispatch4(uint8_t id)
{
    const char *s;
    uint8_t len;
    uint16_t v;
    pk_clear(); /* none of these reads the peephole's record */
    switch (id) {
    case S_CONSTANT:
        def_lit_word(pop());
        break;
    case S_VARIABLE:
        v = data_take(2);
        d_poke(v, 0);
        d_poke(v + 1, 0);
        def_lit_word(v);
        break;
    case S_CREATE: {
        uint8_t k;
        cr_rts = def_lit_word(dp);
        cr_idx = cp_idx;
        cr_word = nwords - 1;
        for (k = 0; k < DOES_ROOM; k++)
            c8(RTS);
        break;
    }
    case S_DOES:
        c_does();
        break;
    case S_TICK:
    case S_BTICK: {
        int16_t i;
        len = need_name(&s);
        i = find(s, len);
        if (i < 0)
            undefined(s, len);
        if (id == S_TICK)
            push(hd.xt);
        else
            c_lit(hd.xt);
        break;
    }
    case S_DOTQ:
    case S_DOTPAREN:
    case S_SQUOTE:
    case S_ABORTQ:
    case S_CQUOTE:
    case S_SBQUOTE:
        string_word(id);
        break;
    case S_MTRAILING: { /* ( a u -- a u' ): without trailing spaces */
        uint16_t u = pop(), a = pop();
        while (u && d_peek(a + u - 1) == ' ')
            u--;
        push(a);
        push(u);
        break;
    }
    case S_BLANK: { /* ( a u -- ) */
        uint16_t u = pop(), a = pop();
        while (u--)
            d_poke(a++, ' ');
        break;
    }
    case S_CMOVE:     /* ( a1 a2 u -- ): from the low end */
    case S_CMOVEUP: { /* from the high end */
        uint16_t u = pop(), a2 = pop(), a1 = pop();
        if (id == S_CMOVE)
            for (; u; u--)
                d_poke(a2++, d_peek(a1++));
        else
            while (u--)
                d_poke(a2 + u, d_peek(a1 + u));
        break;
    }
    case S_COMPARE: {
        uint16_t u2 = pop(), a2 = pop(), u1 = pop();
        push((uint16_t)(int16_t)compare(pop(), u1, a2, u2));
        break;
    }
    case S_SEARCH:
        search();
        break;
    case S_SLITERAL: { /* ( a u -- ): the string copied into data space */
        uint16_t u = pop(), a = pop(), d = data_take(u), k;
        for (k = 0; k < u; k++)
            d_poke(d + k, d_peek(a + k));
        c_lit(d);
        c_lit(u);
        break;
    }
    case S_REPLACES: {
        uint16_t nn = pop(), na = pop(), tn = pop();
        replaces(pop(), tn, na, nn);
        break;
    }
    case S_SUBSTITUTE:
        substitute();
        break;
    case S_UNESCAPE:
        unescape();
        break;
    case S_SYNONYM: { /* SYNONYM new old: new is old under another name */
        const char *o;
        uint8_t olen;
        len = need_name(&s);
        olen = need_name(&o);
        if (find(o, olen) < 0)
            undefined(o, olen);
        cr_word = NO_WORD;
        add_header(s, len, hd.xt, hd.flags, hd.val, hd.ilen);
        break;
    }
    case S_BUFFER: /* ( u "name" -- ): a named, uninitialised area */
        v = data_take(pop());
        def_lit_word(v);
        break;
    /* MARKER name: name puts back the headers, code and data space as
       they were before it (sys3.c's (marker), from 7 bytes kept here) */
    case S_MARKER: {
        uint16_t a, xt, nw = nwords, nn = nnames;
        len = need_name(&s);
        cr_word = NO_WORD;
        code_room(16);
        a = data_take(13);
        d_poke(a, (uint8_t)nw);
        d_poke(a + 1, (uint8_t)(nw >> 8));
        d_poke(a + 2, (uint8_t)nn);
        d_poke(a + 3, (uint8_t)(nn >> 8));
        d_poke(a + 4, (uint8_t)cp);
        d_poke(a + 5, (uint8_t)(cp >> 8));
        d_poke(a + 6, cp_idx);
        d_poke(a + 7, (uint8_t)dp_other); /* the other place for data, and */
        d_poke(a + 8, (uint8_t)(dp_other >> 8)); /* which is in use */
        d_poke(a + 9, dp_fast);
        d_poke(a + 10, (uint8_t)far_ho); /* far memory's next byte */
        d_poke(a + 11, (uint8_t)(far_ho >> 8));
        d_poke(a + 12, far_hb);
        xt = xt_of(cp_idx, cp);
        c_lit(a);
        c_sys(S_MARKER_RT);
        c8(RTS);
        add_header(s, len, xt, 0, 0, 0);
        break;
    }
    case S_BCOMPILE: /* [COMPILE] name: compile it as if it weren't immediate */
        len = need_name(&s);
        if (find(s, len) < 0)
            undefined(s, len);
        if (hd.flags & F_IMM)
            c_call(hd.xt);
        else
            c_word();
        break;
    /* VALUE: its code is the fused fetch of its cell (as "variable @"),
       copied inline where it is used; TO stores into that cell. */
    /* 2VALUE ( x1 x2 ): x2 at its cell, x1 after it (as 2!), and two
       fetches. The header flags are all in use, so TO tells the two
       kinds apart by the inline length: 7 bytes, or 14. */
    case S_VALUE:
    case S_2VALUE: {
        uint8_t two = id == S_2VALUE;
        uint16_t a = data_take(two ? 4 : 2), xt;
        d_poke16(a, pop());
        if (two)
            d_poke16(a + 2, pop());
        len = need_name(&s);
        cr_word = NO_WORD;
        code_room(16);
        xt = xt_of(cp_idx, cp);
        if (two)
            c_ya(a + 2, r_fetch_ya);
        c_ya(a, r_fetch_ya);
        c8(RTS);
        add_header(s, len, xt, F_INLINE | F_VALUE, a, two ? 14 : 7);
        break;
    }
    case S_TO:
        need_word(F_VALUE, ERR_NOTVALUE);
        if (state) {
            c_ya(hd.val, r_store_ya);
            if (hd.ilen == 14)
                c_ya(hd.val + 2, r_store_ya);
        } else {
            d_poke16(hd.val, pop());
            if (hd.ilen == 14)
                d_poke16(hd.val + 2, pop());
        }
        break;
    case S_2CONSTANT: { /* ( x1 x2 "name" ): two literals, copied inline */
        uint16_t x2 = pop(), x1 = pop(), xt, at;
        len = need_name(&s);
        cr_word = NO_WORD;
        code_room(24);
        xt = xt_of(cp_idx, cp);
        at = cp;
        c_lit(x1);
        c_lit(x2);
        pk_clear(); /* that code isn't the definition being compiled */
        v = cp - at;
        c8(RTS);
        add_header(s, len, xt, F_INLINE, 0, (uint8_t)v);
        break;
    }
    case S_2VARIABLE:
        v = data_take(4);
        d_poke16(v, 0);
        d_poke16(v + 2, 0);
        def_lit_word(v);
        break;
    case S_2LITERAL: { /* ( x1 x2 ) */
        uint16_t x2 = pop();
        c_lit(pop());
        c_lit(x2);
        break;
    }
    /* DEFER: 7 bytes of code that IS changes (sys3.c's defer_store), then
       the xt it runs (for DEFER@). Until IS, it stops with an error. */
    case S_DEFER: {
        uint16_t xt;
        len = need_name(&s);
        cr_word = NO_WORD;
        code_room(9);
        xt = xt_of(cp_idx, cp);
        c8(LDA_I);
        c8(ERR_DEFERUNSET);
        c8(JMP);
        c16((uint16_t)(uintptr_t)f_abort);
        c8(RTS);
        c8(RTS);
        c8(0); /* the xt */
        c8(0);
        add_header(s, len, xt, F_DEFER, 0, 0);
        break;
    }
    case S_IS:        /* ( xt -- ) IS name */
    case S_ACTIONOF:  /* ( -- xt ) ACTION-OF name */
        need_word(F_DEFER, ERR_NOTDEFER);
        v = id == S_IS ? S_DEFERSTORE : S_DEFERFETCH;
        if (state) {
            c_lit(hd.xt);
            c_sys((uint8_t)v);
        } else {
            push(hd.xt);
            sys3_far((uint8_t)v);
        }
        break;
    case S_POSTPONE:
        postpone();
        break;
    case S_EVALUATE: {
        uint16_t u = pop();
        evaluate(pop(), u);
        break;
    }
    case S_CHAR:
    case S_BCHAR:
        len = need_name(&s);
        if (id == S_CHAR)
            push((uint8_t)s[0]);
        else
            c_lit((uint8_t)s[0]);
        break;
    }
}
