/* sys2.c — the Forth prototype's second system bank: start-up (the
   kernel's and the C words' headers), number printing, WORDS and the
   error messages. Reached from bank 1 and main.c through main.c's FAR
   wrappers. */
#pragma clang section text = ".fsys2.text" rodata = ".fsys2.rodata"

#include <cbm.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "console.h" /* x16-kit/console: con_more_end */
#include "forth.h"
#include "fsys.h"


/* kernel.s: each primitive and its end */
#define K(n) extern char fk_##n[], fk_##n##_end[] /* kernel.s's fk_ symbols (Forth's kernel: not w_, which X16 Logo uses) */
K(dup); K(drop); K(swap); K(over); K(rot); K(nip); K(tuck); K(2dup);
K(2drop); K(qdup); K(plus); K(minus); K(1plus); K(1minus); K(2star);
K(2slash); K(and); K(or); K(xor); K(invert); K(negate); K(abs); K(eq);
K(ne); K(lt); K(gt); K(ult); K(0eq); K(0lt); K(0ne); K(fetch); K(store);
K(cfetch); K(cstore); K(pstore); K(tor); K(rfrom); K(rfetch); K(i); K(j);
K(unloop); K(mplus); K(ffetch); K(fstore); K(fcfetch); K(fcstore); K(fmove); K(ffill); K(0gt); K(ugt); K(stod); K(max); K(min); K(lshift);
K(rshift); K(2swap); K(2over); K(cellplus); K(noop); K(2tor); K(2rfrom);
K(2rfetch); K(within); K(slstring);
K(dplus); K(dminus); K(dnegate); K(dabs); K(d2star); K(d2slash); K(d0lt); K(d0eq); K(deq); K(dlt); K(dult); K(dtos); K(dmax); K(dmin); K(2rot);
extern char fk_do[], fk_qdo[], fk_ploop[], fk_umstar[], fk_star[], fk_ummod[],
    fk_slmod[], fk_slash[], fk_mod[], fk_execute[], fk_emit[], fk_catch[], fk_smrem[],
    fk_fmmod[], fk_mstar[], fk_ssmod[], fk_starslash[];
extern char fk_atxy[], fk_ms[], fk_ntor[], fk_ntor_end[], fk_nrfrom[], fk_nrfrom_end[];


__attribute__((noinline)) static void emit(char c) { f_putc((uint8_t)c); } /* (fcon.c: the console) */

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

/* The words written in C: name, number, flags. The names are packed
   in one string, each ended by a 0 (a string literal is resident even
   in a banked file; a named array, as these, is in bank 2), so a long
   name costs nothing in the others. */
#define SYSWORDS(X) \
    X(".", S_DOT, 0) \
    X("u.", S_UDOT, 0) \
    X("d.", S_DDOT, 0) \
    X(".s", S_DOTS, 0) \
    X("cr", S_CR, 0) \
    X("space", S_SPACE, 0) \
    X("spaces", S_SPACES, 0) \
    X("type", S_TYPE, 0) \
    X(":", S_COLON, 0) \
    X(";", S_SEMI, F_IMM | F_CONLY) \
    X("constant", S_CONSTANT, 0) \
    X("variable", S_VARIABLE, 0) \
    X("create", S_CREATE, 0) \
    X("does>", S_DOES, F_IMM | F_CONLY) \
    X("allot", S_ALLOT, 0) \
    X(",", S_COMMA, 0) \
    X("c,", S_CCOMMA, 0) \
    X("here", S_HERE, 0) \
    X("'", S_TICK, 0) \
    X("[']", S_BTICK, F_IMM | F_CONLY) \
    X("immediate", S_IMMEDIATE, 0) \
    X("literal", S_LITERAL, F_IMM | F_CONLY) \
    X("if", S_IF, F_IMM | F_CONLY) \
    X("else", S_ELSE, F_IMM | F_CONLY) \
    X("then", S_THEN, F_IMM | F_CONLY) \
    X("begin", S_BEGIN, F_IMM | F_CONLY) \
    X("until", S_UNTIL, F_IMM | F_CONLY) \
    X("again", S_AGAIN, F_IMM | F_CONLY) \
    X("while", S_WHILE, F_IMM | F_CONLY) \
    X("repeat", S_REPEAT, F_IMM | F_CONLY) \
    X("do", S_DO, F_IMM | F_CONLY) \
    X("?do", S_QDO, F_IMM | F_CONLY) \
    X("loop", S_LOOP, F_IMM | F_CONLY) \
    X("+loop", S_PLOOP, F_IMM | F_CONLY) \
    X("leave", S_LEAVE, F_IMM | F_CONLY) \
    X("exit", S_EXIT, F_IMM | F_CONLY) \
    X("recurse", S_RECURSE, F_IMM | F_CONLY) \
    X("(", S_PAREN, F_IMM) \
    X("\\", S_BACKSLASH, F_IMM) \
    X(".\"", S_DOTQ, F_IMM) \
    X("decimal", S_DECIMAL, 0) \
    X("hex", S_HEX, 0) \
    X("words", S_WORDS, 0) \
    X("bye", S_BYE, 0) \
    X("depth", S_DEPTH, 0) \
    X("char", S_CHAR, 0) \
    X("[char]", S_BCHAR, F_IMM | F_CONLY) \
    X("[", S_LBRACKET, F_IMM) \
    X("]", S_RBRACKET, 0) \
    X("abort", S_ABORT, 0) \
    X("quit", S_QUIT, 0) \
    X("2@", S_2FETCH, 0) \
    X("2!", S_2STORE, 0) \
    X("fill", S_FILL, 0) \
    X("erase", S_ERASE, 0) \
    X("move", S_MOVE, 0) \
    X("source", S_SOURCE, 0) \
    X("word", S_WORD, 0) \
    X("find", S_FIND, 0) \
    X(">number", S_TONUMBER, 0) \
    X("key", S_KEY, 0) \
    X("accept", S_ACCEPT, 0) \
    X("environment?", S_ENVQ, 0) \
    X("pick", S_PICK, 0) \
    X("roll", S_ROLL, 0) \
    X("pad", S_PAD, 0) \
    X("unused", S_UNUSED, 0) \
    X("fast", S_FAST, 0) \
    X("banked", S_BANKED, 0) \
    X("(far-allot)", S_FARALLOT, 0) \
    X("far-unused", S_FARUNUSED, 0) \
    X("parse", S_PARSE, 0) \
    X("parse-name", S_PARSENAME, 0) \
    X("source-id", S_SOURCEID, 0) \
    X("refill", S_REFILL, 0) \
    X("save-input", S_SAVEINPUT, 0) \
    X("restore-input", S_RESTOREINPUT, 0) \
    X("s\\\"", S_SBQUOTE, F_IMM) \
    X("buffer:", S_BUFFER, 0) \
    X("marker", S_MARKER, 0) \
    X("[compile]", S_BCOMPILE, F_IMM | F_CONLY) \
    X("2value", S_2VALUE, 0) \
    X("2constant", S_2CONSTANT, 0) \
    X("2variable", S_2VARIABLE, 0) \
    X("2literal", S_2LITERAL, F_IMM | F_CONLY) \
    X("d.r", S_DDOTR, 0) \
    X("m*/", S_MSTARSLASH, 0) \
    X("key?", S_KEYQ, 0) \
    X("time&date", S_TIMEDATE, 0) \
    X("ahead", S_AHEAD, F_IMM | F_CONLY) \
    X("cs-pick", S_CSPICK, 0) \
    X("cs-roll", S_CSROLL, 0) \
    X("synonym", S_SYNONYM, 0) \
    X("open-file", S_OPENFILE, 0) \
    X("create-file", S_CREATEFILE, 0) \
    X("close-file", S_CLOSEFILE, 0) \
    X("read-file", S_READFILE, 0) \
    X("read-line", S_READLINE, 0) \
    X("write-file", S_WRITEFILE, 0) \
    X("write-line", S_WRITELINE, 0) \
    X("file-position", S_FILEPOSITION, 0) \
    X("file-size", S_FILESIZE, 0) \
    X("reposition-file", S_REPOSITIONFILE, 0) \
    X("resize-file", S_RESIZEFILE, 0) \
    X("delete-file", S_DELETEFILE, 0) \
    X("rename-file", S_RENAMEFILE, 0) \
    X("file-status", S_FILESTATUS, 0) \
    X("flush-file", S_FLUSHFILE, 0) \
    X("include-file", S_INCLUDEFILE, 0) \
    X("included", S_INCLUDED, 0) \
    X("required", S_REQUIRED, 0) \
    X("include", S_INCLUDE, 0) \
    X("require", S_REQUIRE, 0) \
    X("-trailing", S_MTRAILING, 0) \
    X("blank", S_BLANK, 0) \
    X("cmove", S_CMOVE, 0) \
    X("cmove>", S_CMOVEUP, 0) \
    X("compare", S_COMPARE, 0) \
    X("search", S_SEARCH, 0) \
    X("sliteral", S_SLITERAL, F_IMM | F_CONLY) \
    X("replaces", S_REPLACES, 0) \
    X("substitute", S_SUBSTITUTE, 0) \
    X("unescape", S_UNESCAPE, 0) \
    X(">body", S_TOBODY, 0) \
    X("<#", S_LTNUM, 0) \
    X("#", S_NUM, 0) \
    X("#s", S_NUMS, 0) \
    X("#>", S_NUMGT, 0) \
    X("hold", S_HOLD, 0) \
    X("holds", S_HOLDS, 0) \
    X("sign", S_SIGN, 0) \
    X(".r", S_DOTR, 0) \
    X("u.r", S_UDOTR, 0) \
    X("throw", S_THROW, 0) \
    X(".(", S_DOTPAREN, F_IMM) \
    X("s\"", S_SQUOTE, F_IMM) \
    X("abort\"", S_ABORTQ, F_IMM | F_CONLY) \
    X("evaluate", S_EVALUATE, 0) \
    X("case", S_CASE, F_IMM | F_CONLY) \
    X("of", S_OF, F_IMM | F_CONLY) \
    X("endof", S_ENDOF, F_IMM | F_CONLY) \
    X("endcase", S_ENDCASE, F_IMM | F_CONLY) \
    X(":noname", S_NONAME, 0) \
    X("value", S_VALUE, 0) \
    X("to", S_TO, F_IMM) \
    X("defer", S_DEFER, 0) \
    X("is", S_IS, F_IMM) \
    X("action-of", S_ACTIONOF, F_IMM) \
    X("defer!", S_DEFERSTORE, 0) \
    X("defer@", S_DEFERFETCH, 0) \
    X("c\"", S_CQUOTE, F_IMM | F_CONLY) \
    X("count", S_COUNT, 0) \
    X("postpone", S_POSTPONE, F_IMM | F_CONLY) \
    X("compile,", S_COMPILEC, 0) \
    X("[if]", S_BIF, F_IMM) \
    X("[else]", S_BELSE, F_IMM) \
    X("[then]", S_BTHEN, F_IMM)
#define SW_NAME(n, id, f) n "\0"
#define SW_ID(n, id, f) id,
#define SW_FLAGS(n, id, f) f,
static const char sys_names[] = SYSWORDS(SW_NAME);
static const uint8_t sys_ids[] = {SYSWORDS(SW_ID)};
static const uint8_t sys_flags[] = {SYSWORDS(SW_FLAGS)};


/* ---- the kernel's words -------------------------------------------------- */

/* The kernel's words: name, code, end (0 if it is only called, else
   the code up to the end is copied inline, without its rts), flags;
   the names packed as SYSWORDS's. */
#define KWORDS(X) \
    X("dup", fk_dup, fk_dup_end, F_INLINE) \
    X("drop", fk_drop, fk_drop_end, F_INLINE) \
    X("swap", fk_swap, fk_swap_end, F_INLINE) \
    X("over", fk_over, fk_over_end, F_INLINE) \
    X("rot", fk_rot, fk_rot_end, F_INLINE) \
    X("nip", fk_nip, fk_nip_end, F_INLINE) \
    X("tuck", fk_tuck, fk_tuck_end, F_INLINE) \
    X("2dup", fk_2dup, fk_2dup_end, F_INLINE) \
    X("2drop", fk_2drop, fk_2drop_end, F_INLINE) \
    X("?dup", fk_qdup, fk_qdup_end, F_INLINE) \
    X("+", fk_plus, fk_plus_end, F_INLINE) \
    X("-", fk_minus, fk_minus_end, F_INLINE) \
    X("1+", fk_1plus, fk_1plus_end, F_INLINE) \
    X("1-", fk_1minus, fk_1minus_end, F_INLINE) \
    X("2*", fk_2star, fk_2star_end, F_INLINE) \
    X("2/", fk_2slash, fk_2slash_end, F_INLINE) \
    X("and", fk_and, fk_and_end, F_INLINE) \
    X("or", fk_or, fk_or_end, F_INLINE) \
    X("xor", fk_xor, fk_xor_end, F_INLINE) \
    X("invert", fk_invert, fk_invert_end, F_INLINE) \
    X("negate", fk_negate, fk_negate_end, F_INLINE) \
    X("abs", fk_abs, fk_abs_end, F_INLINE) \
    X("=", fk_eq, fk_eq_end, F_INLINE) \
    X("<>", fk_ne, fk_ne_end, F_INLINE) \
    X("<", fk_lt, fk_lt_end, F_INLINE) \
    X(">", fk_gt, fk_gt_end, F_INLINE) \
    X("u<", fk_ult, fk_ult_end, F_INLINE) \
    X("0=", fk_0eq, fk_0eq_end, F_INLINE) \
    X("0<", fk_0lt, fk_0lt_end, F_INLINE) \
    X("0<>", fk_0ne, fk_0ne_end, F_INLINE) \
    X("0>", fk_0gt, fk_0gt_end, F_INLINE) \
    X("u>", fk_ugt, fk_ugt_end, F_INLINE) \
    X("@", fk_fetch, fk_fetch_end, F_INLINE) \
    X("!", fk_store, fk_store_end, F_INLINE) \
    X("c@", fk_cfetch, fk_cfetch_end, F_INLINE) \
    X("c!", fk_cstore, fk_cstore_end, F_INLINE) \
    X("+!", fk_pstore, fk_pstore_end, F_INLINE) \
    X("i", fk_i, fk_i_end, F_INLINE) \
    X("j", fk_j, fk_j_end, F_INLINE) \
    X("unloop", fk_unloop, fk_unloop_end, F_INLINE) \
    X("m+", fk_mplus, fk_mplus_end, F_INLINE) \
    X("far@", fk_ffetch, fk_ffetch_end, F_INLINE) /* far memory (resident.s) */ \
    X("far!", fk_fstore, fk_fstore_end, F_INLINE) \
    X("far-c@", fk_fcfetch, fk_fcfetch_end, F_INLINE) \
    X("far-c!", fk_fcstore, fk_fcstore_end, F_INLINE) \
    X("far-move", fk_fmove, fk_fmove_end, F_INLINE) \
    X("far-fill", fk_ffill, fk_ffill_end, F_INLINE) \
    X("cells", fk_2star, fk_2star_end, F_INLINE) \
    X(">r", fk_tor, fk_tor_end, F_INLINE | F_CONLY) \
    X("r>", fk_rfrom, fk_rfrom_end, F_INLINE | F_CONLY) \
    X("r@", fk_rfetch, fk_rfetch_end, F_INLINE | F_CONLY) \
    X("um*", fk_umstar, 0, 0) \
    X("*", fk_star, 0, 0) \
    X("um/mod", fk_ummod, 0, 0) \
    X("/mod", fk_slmod, 0, 0) \
    X("/", fk_slash, 0, 0) \
    X("mod", fk_mod, 0, 0) \
    X("execute", fk_execute, 0, 0) \
    X("emit", fk_emit, 0, 0) \
    X("catch", fk_catch, 0, 0) \
    X("sm/rem", fk_smrem, 0, 0) \
    X("fm/mod", fk_fmmod, 0, 0) \
    X("m*", fk_mstar, 0, 0) \
    X("*/mod", fk_ssmod, 0, 0) \
    X("*/", fk_starslash, 0, 0) \
    X("s>d", fk_stod, fk_stod_end, F_INLINE) \
    X("max", fk_max, fk_max_end, F_INLINE) \
    X("min", fk_min, fk_min_end, F_INLINE) \
    X("lshift", fk_lshift, fk_lshift_end, F_INLINE) \
    X("rshift", fk_rshift, fk_rshift_end, F_INLINE) \
    X("2swap", fk_2swap, fk_2swap_end, F_INLINE) \
    X("2over", fk_2over, fk_2over_end, F_INLINE) \
    X("cell+", fk_cellplus, fk_cellplus_end, F_INLINE) \
    X("char+", fk_1plus, fk_1plus_end, F_INLINE) \
    X("chars", fk_noop, fk_noop_end, F_INLINE) \
    X("align", fk_noop, fk_noop_end, F_INLINE) \
    X("aligned", fk_noop, fk_noop_end, F_INLINE) \
    X("within", fk_within, fk_within_end, F_INLINE) \
    X("bin", fk_noop, fk_noop_end, F_INLINE) \
    X("d+", fk_dplus, fk_dplus_end, F_INLINE) \
    X("d-", fk_dminus, fk_dminus_end, F_INLINE) \
    X("dnegate", fk_dnegate, fk_dnegate_end, F_INLINE) \
    X("dabs", fk_dabs, fk_dabs_end, F_INLINE) \
    X("d2*", fk_d2star, fk_d2star_end, F_INLINE) \
    X("d2/", fk_d2slash, fk_d2slash_end, F_INLINE) \
    X("d0<", fk_d0lt, fk_d0lt_end, F_INLINE) \
    X("d0=", fk_d0eq, fk_d0eq_end, F_INLINE) \
    X("d=", fk_deq, fk_deq_end, F_INLINE) \
    X("d<", fk_dlt, fk_dlt_end, F_INLINE) \
    X("du<", fk_dult, fk_dult_end, F_INLINE) \
    X("d>s", fk_dtos, fk_dtos_end, F_INLINE) \
    X("dmax", fk_dmax, fk_dmax_end, F_INLINE) \
    X("dmin", fk_dmin, fk_dmin_end, F_INLINE) \
    X("2rot", fk_2rot, fk_2rot_end, F_INLINE) \
    X("/string", fk_slstring, fk_slstring_end, F_INLINE) \
    X("2>r", fk_2tor, fk_2tor_end, F_INLINE | F_CONLY) \
    X("2r>", fk_2rfrom, fk_2rfrom_end, F_INLINE | F_CONLY) \
    X("2r@", fk_2rfetch, fk_2rfetch_end, F_INLINE | F_CONLY) \
    X("at-xy", fk_atxy, 0, 0) \
    X("ms", fk_ms, 0, 0) \
    X("n>r", fk_ntor, fk_ntor_end, F_INLINE | F_CONLY) \
    X("nr>", fk_nrfrom, fk_nrfrom_end, F_INLINE | F_CONLY)
#define KW_NAME(n, c, e, f) n "\0"
#define KW_CODE(n, c, e, f) c,
#define KW_END(n, c, e, f) e,
#define KW_FLAGS(n, c, e, f) f,
/* the kernel words' names: in bank 1, where there is room (bank 2 is
   full), read a byte at a time at start-up */
__attribute__((section(".fsys1.rodata.kw_names"))) const char kw_names[] = KWORDS(KW_NAME);
static char *const kw_code[] = {KWORDS(KW_CODE)};
static char *const kw_end[] = {KWORDS(KW_END)};
static const uint8_t kw_flags[] = {KWORDS(KW_FLAGS)};

static uint16_t xt_of(uint8_t idx, uint16_t a) { return ((uint16_t)idx << 13) | (a & 0x1FFF); }

/* code at cp in bank DICT0, while starting up */
static void k8(uint8_t b) { cb_poke(DICT0, cp++, b); }

static void k16(uint16_t w)
{
    k8((uint8_t)w);
    k8((uint8_t)(w >> 8));
}

/* the length of the packed name at n */
static uint8_t name_len(const char *n)
{
    uint8_t len = 0;
    while (n[len])
        len++;
    return len;
}

static void add_kernel(void)
{
    uint16_t a = (uint16_t)(uintptr_t)kw_names;
    uint8_t k;
    char buf[32];
    for (k = 0; k < sizeof kw_flags; k++) {
        uint8_t len = 0, ilen = 0;
        while ((buf[len] = (char)cb_peek(SYS_BANK, a++)) != 0)
            len++;
        if (kw_end[k])
            ilen = (uint8_t)(kw_end[k] - kw_code[k] - 1); /* without the rts */
        add_header(buf, len, xt_of(0, (uint16_t)(uintptr_t)kw_code[k]), kw_flags[k], 0, ilen);
    }
}

/* Each C word gets a stub after the kernel: lda #id / jsr f_sys / rts
   (the X16's words: jsr f_x16, and 256 + id in the header). A
   definition copies its first 5 bytes inline. */
static void add_stub(const char *n, uint8_t len, uint8_t id, uint8_t flags, char *entry,
                     uint16_t base)
{
    uint16_t xt = xt_of(0, cp);
    k8(0xA9); /* lda #id */
    k8(id);
    k8(0x20); /* jsr f_sys or f_x16 */
    k16((uint16_t)(uintptr_t)entry);
    k8(0x60); /* rts */
    add_header(n, len, xt, flags | F_SYS | F_INLINE, base + id, 5);
}

/* the X16's words' names and numbers are bank 6's (sys6.c: bank 2 has
   no room), copied out a name at a time */
static void add_const(const char *name, uint16_t v); /* below */

static void add_sys(void)
{
    const char *n = sys_names;
    uint16_t a = (uint16_t)(uintptr_t)x16_names;
    uint8_t k;
    char buf[32];
    uint8_t nw = cb_peek(X16_TABLE_BANK, (uint16_t)(uintptr_t)&x16_count[0]),
            nc = cb_peek(X16_TABLE_BANK, (uint16_t)(uintptr_t)&x16_count[1]);
    for (k = 0; k < sizeof sys_ids; k++) {
        uint8_t len = name_len(n);
        add_stub(n, len, sys_ids[k], sys_flags[k], f_sys, 0);
        n += len + 1;
    }
    /* then the program's X16 words (f_x16's) and constants, from its
       table in bank X16_TABLE_BANK (fsys.h): nw words, then nc constants,
       whose names follow the words' (FORTH.PRG's: JOYSTICK's bits, in bit
       order, so each is 1 << its place) */
    for (k = 0; k < nw + nc; k++) {
        uint8_t len = 0;
        while ((buf[len] = (char)cb_peek(X16_TABLE_BANK, a++)) != 0)
            len++;
        if (k < nw)
            add_stub(buf, len, cb_peek(X16_TABLE_BANK, (uint16_t)(uintptr_t)&x16_ids[k]), 0, f_x16,
                     X16_ID);
        else
            add_const(buf, (uint16_t)(1u << (k - nw)));
    }
}

/* A constant made at start-up: compiled as its literal, and code that
   pushes it (dex dex lda #lo sta 0,x lda #hi sta 1,x rts) for EXECUTE.
   In the first code bank only, after the kernel. */
static void add_const(const char *name, uint16_t v)
{
    add_header(name, name_len(name), xt_of(0, cp), F_LIT, v, 0);
#if defined(FORTH_DS_ABS)
    b1_c_lit(v); /* the compiler's literal (sys.c): the stack absolute,X */
    b1_c8(0x60);
    b1_pk_clear();
    return;
#endif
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

/* ---- the prelude ------------------------------------------------------
   Words written in Forth, compiled at start-up as if typed in: where a
   word is simplest in Forth, its source costs bank 2 about a byte a
   character, and its code goes in a code bank, where there is room.
   One definition a line, each under TIBMAX characters. */
static const char prelude[] =
    /* Facility: structures */
    ": begin-structure create here 0 0 , does> @ ;\n"
    ": end-structure swap ! ;\n"
    ": +field create over , + does> @ + ;\n"
    ": field: aligned 1 cells +field ;\n"
    ": cfield: 1 chars +field ;\n"
    /* Facility: the screen and keys ($93 clears the screen) */
    ": page 147 emit ;\n"
    ": emit? true ;\n"
    ": ekey key ;\n"
    ": ekey? key? ;\n"
    ": ekey>char dup 32 127 within over 160 256 within or ;\n"
    /* Programming-Tools */
    ": ? @ . ;\n"
    ": [defined] bl word find nip 0<> ; immediate\n"
    ": [undefined] bl word find nip 0= ; immediate\n"
    ": dump base @ >r hex 0 ?do i 8 mod 0= if cr dup i + 4 u.r [char] : emit then"
    " dup i + c@ 3 u.r loop drop cr r> base ! ;\n";

/* a prelude in a bank (bank 2's, or bank 9's EDIT: edit18.c), a line at
   a time */
static void run_prelude(uint8_t bank, uint16_t p)
{
    char c;
    while ((c = (char)cb_peek(bank, p)) != 0) {
        tlen = 0;
        while ((c = (char)cb_peek(bank, p++)) != '\n')
            tib[tlen++] = c;
        if (f_guard(interp_line))
            on_error(); /* a mistake in the prelude: say so */
    }
}

BANKED_ENTRY void sys_init(void)
{
    uint8_t b;
    cp_idx = 0;
    cp = (uint16_t)(uintptr_t)k_end;
    b18_hash_init(); /* the names' hash, empty (hdr18.c) */
    add_kernel();
    add_sys();
    kernel_top = cp;
    for (b = 1; b < NDICT; b++)
#if defined(FORTH_IN_LOGO)
        /* a byte at a time: cb_copy's 64 resident bytes are Logo's room
           (about 80 ms, once) */
        for (uint16_t a = 0xA000; a < kernel_top; a++)
            cb_poke(DICT0 + b, a, cb_peek(DICT0, a));
#else
        cb_copy(DICT0 + b, DICT0, 0xA000, kernel_top - 0xA000);
#endif
    dp = DATA_START;
    dp_other = FAST_START; /* the fast area, while BANKED is in use */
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
    add_const(BSTR("r/o"), 1); /* sys5.c's file access methods */
    add_const(BSTR("w/o"), 2);
    add_const(BSTR("r/w"), 3);
    run_prelude(SYS2_BANK, (uint16_t)(uintptr_t)prelude);
    run_prelude(FAR_BANK, (uint16_t)(uintptr_t)far_prelude);
    for (b = 0; b < forth_npreludes; b++) /* the program's (FORTH.PRG: EDIT's, fmain.c) */
        run_prelude(forth_preludes[b].bank, (uint16_t)(uintptr_t)forth_preludes[b].text);
}

/* ---- INCLUDE-FILE INCLUDED INCLUDE REQUIRED REQUIRE ------------------
   Here for room: bank 5 (sys5.c) has the files themselves. These open a
   file through sys5_far(S_OPENFILE), read its lines into tib through
   b5_file_refill, and interpret each under a frame of its own (f_guard),
   as EVALUATE does: on an error the file is closed and the calling input
   put back before the error goes on. SOURCE-ID is the fileid meanwhile,
   so REFILL reads the file's next line. */

static void d_poke16(uint16_t a, uint16_t v)
{
    d_poke(a, (uint8_t)v);
    d_poke(a + 1, (uint8_t)(v >> 8));
}

/* interpret file h to its end, then close it */
static void include_h(int8_t h)
{
    char save[TIBMAX];
    uint8_t save_len = tlen, k, r = 0;
    uint16_t save_in = tin, save_id = src_id, save_addr = src_addr;
    uint32_t save_pos = line_pos;
    for (k = 0; k < tlen; k++)
        save[k] = tib[k];
    src_id = FIRST_LFN + h;
    while (b5_file_refill()) {
        r = f_guard(interp_line);
        if (r)
            break;
    }
    cbm_k_close(FIRST_LFN + h);
    f_open[h] = 0;
    for (k = 0; k < save_len; k++)
        tib[k] = save[k];
    tlen = save_len;
    tin = save_in;
    src_id = save_id;
    src_addr = save_addr;
    line_pos = save_pos;
    if (r)
        f_abort(r);
}

/* INCLUDED's names, for REQUIRED: a list in data space like REPLACES's
   ([link][length][name]), trimmed by MARKER (sys3.c) */
uint16_t inc_head;

static uint8_t lower(uint8_t c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

static uint8_t included_before(uint16_t a, uint16_t u)
{
    uint16_t e, k;
    for (e = inc_head; e; e = d_peek16(e)) {
        if (d_peek(e + 2) != u)
            continue;
        for (k = 0; k < u && lower(d_peek(e + 3 + k)) == lower(d_peek(a + k)); k++)
            ;
        if (k == u)
            return 1;
    }
    return 0;
}

/* INCLUDED ( a u -- ): open, note the name, include; can't open: an
   error naming the file */
static void included(uint16_t a, uint16_t u)
{
    uint16_t fid, ior, e, k;
    push(a);
    push(u);
    push(1); /* R/O */
    sys5_far(S_OPENFILE);
    ior = pop();
    fid = pop();
    if (ior) {
        if (u > sizeof err_name - 1)
            u = sizeof err_name - 1;
        for (k = 0; k < u; k++)
            err_name[k] = (char)d_peek(a + k);
        err_name[u] = 0;
        f_abort(ERR_NOINCLUDE);
    }
    if (!included_before(a, u)) {
        e = data_take(3 + u);
        d_poke16(e, inc_head);
        d_poke(e + 2, (uint8_t)u);
        for (k = 0; k < u; k++)
            d_poke(e + 3 + k, d_peek(a + k));
        inc_head = e;
    }
    include_h((int8_t)(fid - FIRST_LFN));
}

/* INCLUDE REQUIRE: the next name in the input */
static uint16_t next_name(uint16_t *a)
{
    uint8_t start, n;
    while (tin < tlen && (uint8_t)tib[tin] <= ' ')
        tin++;
    start = (uint8_t)tin;
    while (tin < tlen && (uint8_t)tib[tin] > ' ')
        tin++;
    n = (uint8_t)tin - start;
    if (!n)
        f_abort(ERR_NONAME);
    if (tin < tlen)
        tin++; /* the blank after it */
    *a = (src_id == 0xFFFF ? src_addr : (uint16_t)(uintptr_t)tib) + start;
    return n;
}

BANKED_ENTRY void sys_dispatch2(uint8_t id)
{
    uint16_t a, u;
    if (id == S_INCLUDEFILE) { /* ( fileid -- ) */
        u = pop() - FIRST_LFN;
        if (u >= NFILES || !f_open[u])
            f_abort(ERR_FILEIO);
        include_h((int8_t)u);
        return;
    }
    if (id == S_INCLUDE || id == S_REQUIRE) {
        u = next_name(&a);
    } else {
        u = pop();
        a = pop();
    }
    if (id == S_INCLUDED || id == S_INCLUDE || !included_before(a, u))
        included(a, u);
}

#ifdef FORTH_IN_LOGO
/* Logo with Forth's own errors (lforth31.c: Logo's arrays), said here,
   not as cases of on_error's switch: its jump table is resident, and
   every case past the last makes it longer (inlined, the compiler folds
   the tests into the switch). FORTH.PRG never raises them, and its bank
   2 is full. True if e was one of them. */
__attribute__((noinline)) static bool logo_error(uint8_t e)
{
    if (e == ERR_NOTARRAY)
        say(BSTR("Not a Logo array"));
    else if (e == ERR_ITEM)
        say(BSTR("No such item, or not a whole number"));
    else
        return false;
    return true;
}
#endif

/* After an error: say what it was, and start again: empty stacks, and
   any definition being compiled undone. */
BANKED_ENTRY void on_error(void)
{
    uint8_t e = f_err;
    con_more_end(); /* the message isn't paged (or dropped, after MORE's Q) */
#ifdef FORTH_IN_LOGO
    if (!logo_error(e))
#endif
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
    case ERR_NOFILE: say(BSTR("File not found")); break;
    case ERR_FILEIO: say(BSTR("File error")); break;
    case ERR_NOINCLUDE: say(err_name); say(BSTR(" can't be opened")); break;
    case ERR_SONG: say(BSTR("Mistake in a pattern, or too many, or no room")); break;
    case ERR_FENCE: say(BSTR("Turtle out of bounds")); break;
    case ERR_SPRITE: say(BSTR("No room for sprite images")); break;
    case ERR_FARADDR: say(BSTR("No such far address")); break;
    case ERR_STOP:
        say(BSTR("Stopped"));
        while (cbm_k_getin()) /* the Ctrl+C, and anything typed meanwhile */
            ;
        break;
    default: say(BSTR("Error")); break;
    }
    if (e != ERR_ABORT && e != ERR_QUIT)
        emit('\r');
    if (state) {
        if (def_word != NO_WORD) { /* :NONAME made no header */
            nwords = def_word;
            nnames = def_nnames;
            b18_hash_trim(); /* the word gone from its bucket too */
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
