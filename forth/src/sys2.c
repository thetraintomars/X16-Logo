/* sys2.c — the Forth prototype's second system bank: start-up (the
   kernel's and the C words' headers), number printing, WORDS and the
   error messages. Reached from bank 1 and main.c through main.c's FAR
   wrappers. */
#pragma clang section text = ".bank2.text" rodata = ".bank2.rodata"

#include <cbm.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"


/* kernel.s: each primitive and its end */
#define K(n) extern char w_##n[], w_##n##_end[]
K(dup); K(drop); K(swap); K(over); K(rot); K(nip); K(tuck); K(2dup);
K(2drop); K(qdup); K(plus); K(minus); K(1plus); K(1minus); K(2star);
K(2slash); K(and); K(or); K(xor); K(invert); K(negate); K(abs); K(eq);
K(ne); K(lt); K(gt); K(ult); K(0eq); K(0lt); K(0ne); K(fetch); K(store);
K(cfetch); K(cstore); K(pstore); K(tor); K(rfrom); K(rfetch); K(i); K(j);
K(unloop); K(mplus); K(0gt); K(ugt); K(stod); K(max); K(min); K(lshift);
K(rshift); K(2swap); K(2over); K(cellplus); K(noop); K(2tor); K(2rfrom);
K(2rfetch); K(within); K(slstring);
K(dplus); K(dminus); K(dnegate); K(dabs); K(d2star); K(d2slash); K(d0lt); K(d0eq); K(deq); K(dlt); K(dult); K(dtos); K(dmax); K(dmin); K(2rot);
extern char w_do[], w_qdo[], w_ploop[], w_umstar[], w_star[], w_ummod[],
    w_slmod[], w_slash[], w_mod[], w_execute[], w_emit[], w_catch[], w_smrem[],
    w_fmmod[], w_mstar[], w_ssmod[], w_starslash[];


static void emit(char c) { cbm_k_chrout((uint8_t)c); }

static void say(const char *s)
{
    while (*s)
        emit(*s++);
}

static uint8_t base(void) { return d_peek(base_addr); }

/* for on_error's messages; Forth's own number printing is sys3.c's */
BANKED_ENTRY void print_u32(uint32_t u, uint8_t neg)
{
    char buf[34];
    uint8_t n = 0, b = base();
    if (b < 2 || b > 36)
        b = 10;
    do {
        uint8_t d = (uint8_t)(u % b);
        buf[n++] = (char)(d < 10 ? '0' + d : 'A' - 10 + d);
        u /= b;
    } while (u);
    if (neg)
        emit('-');
    while (n)
        emit(buf[--n]);
    emit(' ');
}

BANKED_ENTRY void print_n(int32_t v)
{
    if (v < 0)
        print_u32((uint32_t)-v, 1);
    else
        print_u32((uint32_t)v, 0);
}

BANKED_ENTRY void words(void)
{
    int16_t i;
    for (i = (int16_t)nwords - 1; i >= 0; i--) {
        uint8_t len = hdr_name((uint16_t)i), k;
        if (!len)
            continue; /* hidden */
        for (k = 0; k < len; k++)
            emit(hname[k]);
        emit(' ');
    }
}

/* The names are arrays in the table, not pointers: a string literal
   would be resident (the section pragma covers only named objects),
   and these tables are in bank 2. NAME_MAX characters at most (the
   longest is "restore-input"). */
#define NAME_MAX 14
struct sysw {
    char name[NAME_MAX];
    uint8_t id, flags;
};

static const struct sysw sysws[] = {
    {".", S_DOT, 0},
    {"u.", S_UDOT, 0},
    {"d.", S_DDOT, 0},
    {".s", S_DOTS, 0},
    {"cr", S_CR, 0},
    {"space", S_SPACE, 0},
    {"spaces", S_SPACES, 0},
    {"type", S_TYPE, 0},
    {":", S_COLON, 0},
    {";", S_SEMI, F_IMM | F_CONLY},
    {"constant", S_CONSTANT, 0},
    {"variable", S_VARIABLE, 0},
    {"create", S_CREATE, 0},
    {"does>", S_DOES, F_IMM | F_CONLY},
    {"allot", S_ALLOT, 0},
    {",", S_COMMA, 0},
    {"c,", S_CCOMMA, 0},
    {"here", S_HERE, 0},
    {"'", S_TICK, 0},
    {"[']", S_BTICK, F_IMM | F_CONLY},
    {"immediate", S_IMMEDIATE, 0},
    {"literal", S_LITERAL, F_IMM | F_CONLY},
    {"if", S_IF, F_IMM | F_CONLY},
    {"else", S_ELSE, F_IMM | F_CONLY},
    {"then", S_THEN, F_IMM | F_CONLY},
    {"begin", S_BEGIN, F_IMM | F_CONLY},
    {"until", S_UNTIL, F_IMM | F_CONLY},
    {"again", S_AGAIN, F_IMM | F_CONLY},
    {"while", S_WHILE, F_IMM | F_CONLY},
    {"repeat", S_REPEAT, F_IMM | F_CONLY},
    {"do", S_DO, F_IMM | F_CONLY},
    {"?do", S_QDO, F_IMM | F_CONLY},
    {"loop", S_LOOP, F_IMM | F_CONLY},
    {"+loop", S_PLOOP, F_IMM | F_CONLY},
    {"leave", S_LEAVE, F_IMM | F_CONLY},
    {"exit", S_EXIT, F_IMM | F_CONLY},
    {"recurse", S_RECURSE, F_IMM | F_CONLY},
    {"(", S_PAREN, F_IMM},
    {"\\", S_BACKSLASH, F_IMM},
    {".\"", S_DOTQ, F_IMM},
    {"decimal", S_DECIMAL, 0},
    {"hex", S_HEX, 0},
    {"words", S_WORDS, 0},
    {"bye", S_BYE, 0},
    {"depth", S_DEPTH, 0},
    {"char", S_CHAR, 0},
    {"[char]", S_BCHAR, F_IMM | F_CONLY},
    {"[", S_LBRACKET, F_IMM},
    {"]", S_RBRACKET, 0},
    {"abort", S_ABORT, 0},
    {"quit", S_QUIT, 0},
    {"2@", S_2FETCH, 0},
    {"2!", S_2STORE, 0},
    {"fill", S_FILL, 0},
    {"erase", S_ERASE, 0},
    {"move", S_MOVE, 0},
    {"source", S_SOURCE, 0},
    {"word", S_WORD, 0},
    {"find", S_FIND, 0},
    {">number", S_TONUMBER, 0},
    {"key", S_KEY, 0},
    {"accept", S_ACCEPT, 0},
    {"environment?", S_ENVQ, 0},
    {"pick", S_PICK, 0},
    {"roll", S_ROLL, 0},
    {"pad", S_PAD, 0},
    {"unused", S_UNUSED, 0},
    {"parse", S_PARSE, 0},
    {"parse-name", S_PARSENAME, 0},
    {"source-id", S_SOURCEID, 0},
    {"refill", S_REFILL, 0},
    {"save-input", S_SAVEINPUT, 0},
    {"restore-input", S_RESTOREINPUT, 0},
    {"s\\\"", S_SBQUOTE, F_IMM},
    {"buffer:", S_BUFFER, 0},
    {"marker", S_MARKER, 0},
    {"[compile]", S_BCOMPILE, F_IMM | F_CONLY},
    {"2value", S_2VALUE, 0},
    {"2constant", S_2CONSTANT, 0},
    {"2variable", S_2VARIABLE, 0},
    {"2literal", S_2LITERAL, F_IMM | F_CONLY},
    {"d.r", S_DDOTR, 0},
    {"m*/", S_MSTARSLASH, 0},
    {"-trailing", S_MTRAILING, 0},
    {"blank", S_BLANK, 0},
    {"cmove", S_CMOVE, 0},
    {"cmove>", S_CMOVEUP, 0},
    {"compare", S_COMPARE, 0},
    {"search", S_SEARCH, 0},
    {"sliteral", S_SLITERAL, F_IMM | F_CONLY},
    {"replaces", S_REPLACES, 0},
    {"substitute", S_SUBSTITUTE, 0},
    {"unescape", S_UNESCAPE, 0},
    {">body", S_TOBODY, 0},
    {"<#", S_LTNUM, 0},
    {"#", S_NUM, 0},
    {"#s", S_NUMS, 0},
    {"#>", S_NUMGT, 0},
    {"hold", S_HOLD, 0},
    {"holds", S_HOLDS, 0},
    {"sign", S_SIGN, 0},
    {".r", S_DOTR, 0},
    {"u.r", S_UDOTR, 0},
    {"throw", S_THROW, 0},
    {".(", S_DOTPAREN, F_IMM},
    {"s\"", S_SQUOTE, F_IMM},
    {"abort\"", S_ABORTQ, F_IMM | F_CONLY},
    {"evaluate", S_EVALUATE, 0},
    {"case", S_CASE, F_IMM | F_CONLY},
    {"of", S_OF, F_IMM | F_CONLY},
    {"endof", S_ENDOF, F_IMM | F_CONLY},
    {"endcase", S_ENDCASE, F_IMM | F_CONLY},
    {":noname", S_NONAME, 0},
    {"value", S_VALUE, 0},
    {"to", S_TO, F_IMM},
    {"defer", S_DEFER, 0},
    {"is", S_IS, F_IMM},
    {"action-of", S_ACTIONOF, F_IMM},
    {"defer!", S_DEFERSTORE, 0},
    {"defer@", S_DEFERFETCH, 0},
    {"c\"", S_CQUOTE, F_IMM | F_CONLY},
    {"count", S_COUNT, 0},
    {"postpone", S_POSTPONE, F_IMM | F_CONLY},
    {"compile,", S_COMPILEC, 0},
    {"[if]", S_BIF, F_IMM},
    {"[else]", S_BELSE, F_IMM},
    {"[then]", S_BTHEN, F_IMM},
};

/* ---- the kernel's words -------------------------------------------------- */

struct kw {
    char name[NAME_MAX];
    char *code, *end; /* end: 0 if it is only called */
    uint8_t flags;
};

#define KI(n, s) {s, w_##n, w_##n##_end, F_INLINE}
#define KC(n, s) {s, w_##n, 0, 0}
static const struct kw kws[] = {
    KI(dup, "dup"), KI(drop, "drop"), KI(swap, "swap"), KI(over, "over"),
    KI(rot, "rot"), KI(nip, "nip"), KI(tuck, "tuck"), KI(2dup, "2dup"),
    KI(2drop, "2drop"), KI(qdup, "?dup"), KI(plus, "+"), KI(minus, "-"),
    KI(1plus, "1+"), KI(1minus, "1-"), KI(2star, "2*"), KI(2slash, "2/"),
    KI(and, "and"), KI(or, "or"), KI(xor, "xor"), KI(invert, "invert"),
    KI(negate, "negate"), KI(abs, "abs"), KI(eq, "="), KI(ne, "<>"),
    KI(lt, "<"), KI(gt, ">"), KI(ult, "u<"), KI(0eq, "0="), KI(0lt, "0<"),
    KI(0ne, "0<>"), KI(0gt, "0>"), KI(ugt, "u>"), KI(fetch, "@"), KI(store, "!"), KI(cfetch, "c@"),
    KI(cstore, "c!"), KI(pstore, "+!"), KI(i, "i"), KI(j, "j"),
    KI(unloop, "unloop"), KI(mplus, "m+"), KI(2star, "cells"),
    {">r", w_tor, w_tor_end, F_INLINE | F_CONLY},
    {"r>", w_rfrom, w_rfrom_end, F_INLINE | F_CONLY},
    {"r@", w_rfetch, w_rfetch_end, F_INLINE | F_CONLY},
    KC(umstar, "um*"), KC(star, "*"), KC(ummod, "um/mod"),
    KC(slmod, "/mod"), KC(slash, "/"), KC(mod, "mod"),
    KC(execute, "execute"), KC(emit, "emit"), KC(catch, "catch"),
    KC(smrem, "sm/rem"), KC(fmmod, "fm/mod"), KC(mstar, "m*"),
    KC(ssmod, "*/mod"), KC(starslash, "*/"),
    KI(stod, "s>d"), KI(max, "max"), KI(min, "min"), KI(lshift, "lshift"),
    KI(rshift, "rshift"), KI(2swap, "2swap"), KI(2over, "2over"),
    KI(cellplus, "cell+"), KI(1plus, "char+"), KI(noop, "chars"),
    KI(noop, "align"), KI(noop, "aligned"), KI(within, "within"),
    KI(dplus, "d+"), KI(dminus, "d-"), KI(dnegate, "dnegate"), KI(dabs, "dabs"),
    KI(d2star, "d2*"), KI(d2slash, "d2/"), KI(d0lt, "d0<"), KI(d0eq, "d0="),
    KI(deq, "d="), KI(dlt, "d<"), KI(dult, "du<"), KI(dtos, "d>s"),
    KI(dmax, "dmax"), KI(dmin, "dmin"), KI(2rot, "2rot"), KI(slstring, "/string"),
    {"2>r", w_2tor, w_2tor_end, F_INLINE | F_CONLY},
    {"2r>", w_2rfrom, w_2rfrom_end, F_INLINE | F_CONLY},
    {"2r@", w_2rfetch, w_2rfetch_end, F_INLINE | F_CONLY},
};

static uint16_t xt_of(uint8_t idx, uint16_t a) { return ((uint16_t)idx << 13) | (a & 0x1FFF); }

/* code at cp in bank DICT0, while starting up */
static void k8(uint8_t b) { cb_poke(DICT0, cp++, b); }

static void k16(uint16_t w)
{
    k8((uint8_t)w);
    k8((uint8_t)(w >> 8));
}

/* (Both walk their table with a pointer: indexing 19-byte entries
   would link a multiply routine into resident RAM.) */
static void add_kernel(void)
{
    const struct kw *w;
    for (w = kws; w < kws + sizeof kws / sizeof kws[0]; w++) {
        uint8_t len = 0, ilen = 0;
        while (len < NAME_MAX && w->name[len])
            len++;
        if (w->end)
            ilen = (uint8_t)(w->end - w->code - 1); /* without the rts */
        add_header(w->name, len, xt_of(0, (uint16_t)(uintptr_t)w->code),
                   w->flags, 0, ilen);
    }
}

/* Each C word gets a stub after the kernel: lda #id / jsr f_sys / rts.
   A definition copies its first 5 bytes inline. */
static void add_sys(void)
{
    const struct sysw *w;
    uint8_t id;
    for (w = sysws; w < sysws + sizeof sysws / sizeof sysws[0]; w++) {
        const char *n = w->name;
        uint8_t len = 0;
        uint16_t xt = xt_of(0, cp);
        id = w->id;
        while (len < NAME_MAX && n[len])
            len++;
        k8(0xA9); /* lda #id */
        k8(id);
        k8(0x20); /* jsr f_sys */
        k16((uint16_t)(uintptr_t)f_sys);
        k8(0x60); /* rts */
        add_header(n, len, xt, w->flags | F_SYS | F_INLINE, id, 5);
    }
}

/* A constant made at start-up: compiled as its literal, and code that
   pushes it (dex dex lda #lo sta 0,x lda #hi sta 1,x rts) for EXECUTE.
   In the first code bank only, after the kernel. */
static void add_const(const char *name, uint16_t v)
{
    uint8_t len = 0;
    while (name[len])
        len++;
    add_header(name, len, xt_of(0, cp), F_LIT, v, 0);
    k8(0xCA);
    k8(0xCA);
    k8(0xA9);
    k8((uint8_t)v);
    k8(0x95);
    k8(0);
    k8(0xA9);
    k8((uint8_t)(v >> 8));
    k8(0x95);
    k8(1);
    k8(0x60);
}

BANKED_ENTRY void sys_init(void)
{
    uint8_t b;
    cp_idx = 0;
    cp = (uint16_t)(uintptr_t)k_end;
    add_kernel();
    add_sys();
    kernel_top = cp;
    for (b = 1; b < NDICT; b++)
        cb_copy(DICT0 + b, DICT0, 0xA000, kernel_top - 0xA000);
    dp = DATA_START;
    base_addr = dp; /* BASE: the first cell of data space */
    dp += 2;
    d_poke(base_addr, 10);
    d_poke(base_addr + 1, 0);
    add_const(BSTR("base"), base_addr);
    add_const(BSTR("state"), (uint16_t)(uintptr_t)&state);
    add_const(BSTR(">in"), (uint16_t)(uintptr_t)&tin);
    add_const(BSTR("bl"), ' ');
    add_const(BSTR("true"), 0xFFFF);
    add_const(BSTR("false"), 0);
}

/* After an error: say what it was, and start again: empty stacks, and
   any definition being compiled undone. */
BANKED_ENTRY void on_error(void)
{
    uint8_t e = f_err;
    switch (e) {
    case ERR_LOOPS: say(BSTR("Too many loops inside each other")); break;
    case ERR_DIV0: say(BSTR("Division by zero")); break;
    case ERR_RSTACK: say(BSTR("Return stack full (calls nested too deep)")); break;
    case ERR_DSOVER: say(BSTR("Stack full")); break;
    case ERR_DSUNDER: say(BSTR("Stack empty")); break;
    case ERR_UNDEF: say(err_name); say(BSTR(" isn't defined")); break;
    case ERR_CONLY: say(err_name); say(BSTR(" only works inside a definition")); break;
    case ERR_STRUCT: say(BSTR("Unmatched control structure")); break;
    case ERR_DEFLONG: say(BSTR("Definition too long for a code bank")); break;
    case ERR_CODEFULL: say(BSTR("Code space full")); break;
    case ERR_NONAME: say(BSTR("A name is missing")); break;
    case ERR_DATAFULL: say(BSTR("Data space full")); break;
    case ERR_DICTFULL: say(BSTR("Too many words")); break;
    case ERR_NAMELONG: say(BSTR("Name too long (31 characters at most)")); break;
    case ERR_NOTCREATE: say(BSTR("Needs a word made by CREATE")); break;
    case ERR_STRLONG: say(BSTR("String too long")); break;
    case ERR_THROW: say(BSTR("THROW ")); print_n((int16_t)f_throw); say(BSTR("not caught")); break;
    case ERR_PICTURE: say(BSTR("Number too long for <# #>")); break;
    case ERR_NOTVALUE: say(err_name); say(BSTR(" isn't a VALUE")); break;
    case ERR_NOTDEFER: say(err_name); say(BSTR(" isn't a DEFER word")); break;
    case ERR_DEFERUNSET: say(BSTR("A DEFER word has no action yet (IS)")); break;
    case ERR_ABORTQ: {
        uint16_t k;
        for (k = 0; k < abortq_n; k++)
            emit((char)d_peek(abortq_a + k));
        break;
    }
    case ERR_ABORT: break;
    case ERR_QUIT: break;
    case ERR_DATAUNDER: say(BSTR("ALLOT gave back more than was taken")); break;
    case ERR_RANGE: say(BSTR("Result out of range")); break;
    default: say(BSTR("Error")); break;
    }
    if (e != ERR_ABORT && e != ERR_QUIT)
        emit('\r');
    if (state) {
        if (def_word != NO_WORD) { /* :NONAME made no header */
            nwords = def_word;
            nnames = def_nnames;
        }
        cp = def_cp;
        cp_idx = def_idx;
        state = 0;
    }
    if (e != ERR_QUIT) /* QUIT keeps the data stack */
        f_dsp = DSP0;
    f_lsp = 0;
    f_err = 0;
    skip = 0;
}
