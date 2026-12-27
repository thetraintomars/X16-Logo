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
K(unloop); K(mplus);
extern char w_do[], w_qdo[], w_ploop[], w_umstar[], w_star[], w_ummod[],
    w_slmod[], w_slash[], w_mod[], w_execute[], w_emit[];


static void emit(char c) { cbm_k_chrout((uint8_t)c); }

static void say(const char *s)
{
    while (*s)
        emit(*s++);
}

static uint8_t base(void) { return d_peek(base_addr); }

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
        const char *n = &names[h_name[i]];
        uint8_t k;
        if (h_flags[i] & F_HIDDEN)
            continue;
        for (k = 0; k < (uint8_t)n[0]; k++)
            emit(n[k + 1]);
        emit(' ');
    }
}

struct sysw {
    const char *name;
    uint8_t flags;
};

static const struct sysw sysws[S_COUNT_] = {
    [S_DOT] = {".", 0},
    [S_UDOT] = {"u.", 0},
    [S_DDOT] = {"d.", 0},
    [S_DOTS] = {".s", 0},
    [S_CR] = {"cr", 0},
    [S_SPACE] = {"space", 0},
    [S_SPACES] = {"spaces", 0},
    [S_TYPE] = {"type", 0},
    [S_COLON] = {":", 0},
    [S_SEMI] = {";", F_IMM | F_CONLY},
    [S_CONSTANT] = {"constant", 0},
    [S_VARIABLE] = {"variable", 0},
    [S_CREATE] = {"create", 0},
    [S_ALLOT] = {"allot", 0},
    [S_COMMA] = {",", 0},
    [S_CCOMMA] = {"c,", 0},
    [S_HERE] = {"here", 0},
    [S_TICK] = {"'", 0},
    [S_BTICK] = {"[']", F_IMM | F_CONLY},
    [S_IMMEDIATE] = {"immediate", 0},
    [S_LITERAL] = {"literal", F_IMM | F_CONLY},
    [S_IF] = {"if", F_IMM | F_CONLY},
    [S_ELSE] = {"else", F_IMM | F_CONLY},
    [S_THEN] = {"then", F_IMM | F_CONLY},
    [S_BEGIN] = {"begin", F_IMM | F_CONLY},
    [S_UNTIL] = {"until", F_IMM | F_CONLY},
    [S_AGAIN] = {"again", F_IMM | F_CONLY},
    [S_WHILE] = {"while", F_IMM | F_CONLY},
    [S_REPEAT] = {"repeat", F_IMM | F_CONLY},
    [S_DO] = {"do", F_IMM | F_CONLY},
    [S_QDO] = {"?do", F_IMM | F_CONLY},
    [S_LOOP] = {"loop", F_IMM | F_CONLY},
    [S_PLOOP] = {"+loop", F_IMM | F_CONLY},
    [S_LEAVE] = {"leave", F_IMM | F_CONLY},
    [S_EXIT] = {"exit", F_IMM | F_CONLY},
    [S_RECURSE] = {"recurse", F_IMM | F_CONLY},
    [S_PAREN] = {"(", F_IMM},
    [S_BACKSLASH] = {"\\", F_IMM},
    [S_DOTQ] = {".\"", F_IMM},
    [S_DECIMAL] = {"decimal", 0},
    [S_HEX] = {"hex", 0},
    [S_WORDS] = {"words", 0},
    [S_BYE] = {"bye", 0},
    [S_DEPTH] = {"depth", 0},
    [S_CHAR] = {"char", 0},
    [S_BCHAR] = {"[char]", F_IMM | F_CONLY},
    [S_LBRACKET] = {"[", F_IMM},
    [S_RBRACKET] = {"]", 0},
    [S_ABORT] = {"abort", 0},
    [S_DOTPAREN] = {".(", F_IMM},
};

/* ---- the kernel's words -------------------------------------------------- */

struct kw {
    const char *name;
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
    KI(0ne, "0<>"), KI(fetch, "@"), KI(store, "!"), KI(cfetch, "c@"),
    KI(cstore, "c!"), KI(pstore, "+!"), KI(i, "i"), KI(j, "j"),
    KI(unloop, "unloop"), KI(mplus, "m+"), KI(2star, "cells"),
    {">r", w_tor, w_tor_end, F_INLINE | F_CONLY},
    {"r>", w_rfrom, w_rfrom_end, F_INLINE | F_CONLY},
    {"r@", w_rfetch, w_rfetch_end, F_INLINE | F_CONLY},
    KC(umstar, "um*"), KC(star, "*"), KC(ummod, "um/mod"),
    KC(slmod, "/mod"), KC(slash, "/"), KC(mod, "mod"),
    KC(execute, "execute"), KC(emit, "emit"),
};

static uint16_t xt_of(uint8_t idx, uint16_t a) { return ((uint16_t)idx << 13) | (a & 0x1FFF); }

/* code at cp in bank DICT0, while starting up */
static void k8(uint8_t b) { cb_poke(DICT0, cp++, b); }

static void k16(uint16_t w)
{
    k8((uint8_t)w);
    k8((uint8_t)(w >> 8));
}

static void add_kernel(void)
{
    uint8_t k;
    for (k = 0; k < sizeof kws / sizeof kws[0]; k++) {
        const struct kw *w = &kws[k];
        uint8_t len = 0, ilen = 0;
        while (w->name[len])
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
    uint8_t id;
    for (id = 0; id < S_COUNT_; id++) {
        const char *n = sysws[id].name;
        uint8_t len = 0;
        uint16_t xt = xt_of(0, cp);
        while (n[len])
            len++;
        k8(0xA9); /* lda #id */
        k8(id);
        k8(0x20); /* jsr f_sys */
        k16((uint16_t)(uintptr_t)f_sys);
        k8(0x60); /* rts */
        add_header(n, len, xt, sysws[id].flags | F_SYS | F_INLINE, id, 5);
    }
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
    add_header("base", 4, xt_of(0, cp), F_LIT, base_addr, 0);
    k8(0xCA); /* dex dex lda #lo sta 0,x lda #hi sta 1,x rts */
    k8(0xCA);
    k8(0xA9);
    k8((uint8_t)base_addr);
    k8(0x95);
    k8(0);
    k8(0xA9);
    k8((uint8_t)(base_addr >> 8));
    k8(0x95);
    k8(1);
    k8(0x60);
}

/* After an error: say what it was, and start again: empty stacks, and
   any definition being compiled undone. */
BANKED_ENTRY void on_error(void)
{
    uint8_t e = f_err;
    switch (e) {
    case ERR_LOOPS: say("Too many loops inside each other"); break;
    case ERR_DIV0: say("Division by zero"); break;
    case ERR_RSTACK: say("Return stack full (calls nested too deep)"); break;
    case ERR_DSOVER: say("Stack full"); break;
    case ERR_DSUNDER: say("Stack empty"); break;
    case ERR_UNDEF: say(err_name); say(" isn't defined"); break;
    case ERR_CONLY: say(err_name); say(" only works inside a definition"); break;
    case ERR_STRUCT: say("Unmatched control structure"); break;
    case ERR_DEFLONG: say("Definition too long for a code bank"); break;
    case ERR_CODEFULL: say("Code space full"); break;
    case ERR_NONAME: say("A name is missing"); break;
    case ERR_DATAFULL: say("Data space full"); break;
    case ERR_DICTFULL: say("Too many words"); break;
    case ERR_ABORT: break;
    default: say("Error"); break;
    }
    if (e != ERR_ABORT)
        emit('\r');
    if (state) {
        nwords = def_word;
        nnames = def_nnames;
        cp = def_cp;
        cp_idx = def_idx;
        state = 0;
    }
    f_dsp = DSP0;
    f_lsp = 0;
    f_err = 0;
}
