/* sys.c — the Forth prototype's outer interpreter and compiler, and
   the words written in C that compile control structures (the words
   that define words or parse strings are sys4.c's, which uses the
   helpers here through main.c's b1_* stubs). Runs in bank SYS_BANK; reaches the code and
   data banks only through main.c's helpers.

   Compiled code is subroutine threaded: a call is a jsr (or, to a word
   in another code bank, jsr r_farcall with the bank and address after
   it), small primitives are copied inline, and numbers, constants and
   variables compile as code that pushes the value. */
#pragma clang section text = ".fsys1.text" rodata = ".fsys1.rodata"

#include <cbm.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"

/* kernel.s: what the compiler calls */
extern char fk_do[], fk_qdo[], fk_ploop[];
extern char fk_fetch[], fk_store[], fk_cfetch[], fk_cstore[], fk_eq[], fk_ne[],
    fk_lt[], fk_gt[], fk_ult[], fk_0eq[], fk_0lt[], fk_0ne[], fk_pstore[];
extern char fk_over_end[], fk_eq_end[], fk_drop_end[], fk_over[], fk_drop[];
/* resident.s: @ ! C@ C! on a fixed data-bank address in Y (low) and A */
extern char r_fetch_ya[], r_store_ya[], r_cfetch_ya[], r_cstore_ya[], r_pstore_ya[];
extern char r_fetch_yap[], r_store_yap[], r_cfetch_yap[], r_cstore_yap[], r_pstore_yap[];
extern uint8_t f_pg[]; /* resident.s: the bank for r_*_yap */

/* opcodes */
#define DEX 0xCA
#define INX 0xE8
#define LDA_I 0xA9
#define LDA_ZX 0xB5
#define ORA_ZX 0x15
#define STA_ZX 0x95
#define STZ_ZX 0x74
#define BNE 0xD0
#define BVS 0x70
#define BCC 0x90
#define CPX_I 0xE0
#define CPX_ZP 0xE4
#define JMP 0x4C
#define JSR 0x20
#define RTS 0x60
#define LDY_Z 0xA4
#define STY_Z 0x84
#define DEC_Z 0xC6
#define DEY 0x88
#define CLC 0x18
#define LDA_AY 0xB9
#define ADC_I 0x69
#define STA_AY 0x99
#define LDA_A 0xAD
#define STA_A 0x8D
#define LDY_I 0xA0
#define CMP_ZX 0xD5
#define SBC_ZX 0xF5
#define CMP_I 0xC9
#define SBC_I 0xE9
#define BVC 0x50
#define EOR_I 0x49
#define BMI 0x30
#define BEQ 0xF0
#define ADC_A 0x6D

/* ---- state ------------------------------------------------------------- */

/* STATE and >IN: Forth reads them as cells, through their addresses */
uint16_t state;          /* 0 interpreting, -1 (true) compiling */
uint16_t tin;            /* the parse position in tib */
uint16_t nwords, nnames;
uint8_t cp_idx;          /* the code bank being compiled into */
uint16_t cp;             /* the next byte there */
uint16_t kernel_top;     /* the kernel and stubs: in every bank */
uint16_t dp;             /* data's next byte, in the place in use (fsys.h) */
uint16_t dp_other;       /* the other place's */
uint8_t dp_fast;         /* 1: FAST, the fast area in use */
uint16_t base_addr;      /* BASE's cell */
uint16_t def_word;       /* the word being defined */
uint16_t def_xt;         /* its xt, for RECURSE */
uint16_t def_cp;         /* to undo it after an error */
uint8_t def_idx;
uint16_t def_nnames;
/* CREATE's newest word, for DOES> (fsys.h) */
uint16_t cr_word = NO_WORD;
uint8_t skip;
uint16_t abortq_a, abortq_n;
uint8_t cr_idx;
uint16_t cr_rts;


/* the control-flow stack, while compiling */
#define CS_MAX 16
/* CS_IF: a forward branch to resolve (IF, ELSE, WHILE); CS_BEGIN: a
   place to branch back to. As in Forth 2012, WHILE puts its branch under
   the BEGIN, and REPEAT is AGAIN then THEN, so BEGIN ... WHILE ...
   WHILE ... REPEAT ... ELSE ... THEN works, and so does a REPEAT that
   resolves an IF from outside the loop. */
enum { CS_IF, CS_BEGIN, CS_DO, CS_CASE, CS_OF };
uint8_t cs_n;
/* (in this bank's data, not resident RAM: only this file uses them) */
#define BANK1_DATA __attribute__((section(".fsys1.data.cs")))
static uint8_t cs_kind[CS_MAX] BANK1_DATA;
static uint16_t cs_a[CS_MAX] BANK1_DATA;   /* a jmp operand to patch, or a target */
static uint16_t cs_leave[CS_MAX] BANK1_DATA; /* DO: the LEAVE operands, linked */

/* ---- the data stack, from C ------------------------------------------- */

/* push and pop are in main.c (fsys.h) */

/* ---- output ------------------------------------------------------------ */

static uint8_t base(void) { return d_peek(base_addr); }

static void emit(char c) { f_putc((uint8_t)c); } /* (fcon.c: the console) */

static void say(const char *s)
{
    while (*s)
        emit(*s++);
}

/* ---- headers ----------------------------------------------------------- */

static void name_to_err(const char *s, uint8_t len)
{
    uint8_t k;
    if (len > sizeof err_name - 1)
        len = sizeof err_name - 1;
    for (k = 0; k < len; k++)
        err_name[k] = s[k];
    err_name[len] = 0;
}

/* s isn't a word (or a number): say so. A name longer than any word
   can have says that instead, as err_name would cut it short. */
__attribute__((noreturn)) void undefined(const char *s, uint8_t len)
{
    if (len > NAMEMAX)
        f_abort(ERR_NAMELONG);
    name_to_err(s, len);
    f_abort(ERR_UNDEF);
}

static uint8_t lower(uint8_t c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

/* ---- parsing ----------------------------------------------------------- */

/* The next blank-delimited name. As Forth 2012 has it, the one blank
   that ends it is consumed too, so >IN is past it, and ." S" .( ( and
   WORD start just after it. */
static uint8_t parse_name(const char **s)
{
    uint8_t start, len;
    while (tin < tlen && (uint8_t)tib[tin] <= ' ')
        tin++;
    start = (uint8_t)tin;
    while (tin < tlen && (uint8_t)tib[tin] > ' ')
        tin++;
    len = (uint8_t)tin - start;
    if (tin < tlen)
        tin++; /* the blank after it */
    *s = &tib[start];
    return len;
}

/* The text up to delim, from >IN (just past the blank that ended the
   word before: parse_name consumed it) */
uint8_t parse_to(char delim, const char **s)
{
    uint8_t start, len;
    start = (uint8_t)tin;
    while (tin < tlen && tib[tin] != delim)
        tin++;
    len = tin - start;
    if (tin < tlen)
        tin++; /* past the delimiter */
    *s = &tib[start];
    return len;
}

uint8_t need_name(const char **s)
{
    uint8_t len = parse_name(s);
    if (!len)
        f_abort(ERR_NONAME);
    return len;
}

/* A number in BASE, or with a prefix: $ hex, # decimal, % binary, 'c'.
   A trailing . makes a double. Returns 0 if it isn't one. */
static uint8_t number(const char *s, uint8_t len, uint32_t *v, uint8_t *dbl)
{
    uint8_t b = base(), neg = 0, any = 0;
    uint32_t u = 0;
    *dbl = 0;
    if (len == 3 && s[0] == '\'' && s[2] == '\'') {
        *v = (uint8_t)s[1];
        return 1;
    }
    if (len && s[0] == '$') { b = 16; s++; len--; }
    else if (len && s[0] == '#') { b = 10; s++; len--; }
    else if (len && s[0] == '%') { b = 2; s++; len--; }
    if (len && s[0] == '-') { neg = 1; s++; len--; }
    if (len && s[len - 1] == '.') { *dbl = 1; len--; }
    for (; len; len--, s++) {
        uint8_t c = lower((uint8_t)*s), d;
        if (c >= '0' && c <= '9')
            d = c - '0';
        else if (c >= 'a' && c <= 'z')
            d = c - 'a' + 10;
        else
            return 0;
        if (d >= b)
            return 0;
        u = u * b + d;
        any = 1;
    }
    if (!any)
        return 0;
    *v = neg ? (uint32_t)-(int32_t)u : u;
    return 1;
}

/* ---- compiling --------------------------------------------------------- */

static uint16_t xt_of(uint8_t idx, uint16_t a) { return ((uint16_t)idx << 13) | (a & 0x1FFF); }
static uint16_t xt_addr(uint16_t xt) { return (xt & 0x1FFF) | 0xA000; }

__attribute__((noinline)) void c8(uint8_t b)
{
    if (cp >= CODE_END)
        f_abort(ERR_DEFLONG);
    cb_poke(DICT0 + cp_idx, cp++, b);
}

static void c16(uint16_t w)
{
    c8((uint8_t)w);
    c8((uint8_t)(w >> 8));
}

static void patch16(uint16_t at, uint16_t w)
{
    cb_poke(DICT0 + cp_idx, at, (uint8_t)w);
    cb_poke(DICT0 + cp_idx, at + 1, (uint8_t)(w >> 8));
}

static uint16_t peek16(uint16_t at)
{
    return cb_peek(DICT0 + cp_idx, at) | (uint16_t)cb_peek(DICT0 + cp_idx, at + 1) << 8;
}

/* Starts a new piece of code: moves to the next code bank if fewer than
   `room` bytes are left in this one. */
void code_room(uint16_t room)
{
    if (CODE_END - cp >= room)
        return;
    if (cp_idx + 1 >= NDICT)
        f_abort(ERR_CODEFULL);
    cp_idx++;
    cp = kernel_top;
}

/* ---- the peephole: the last two things compiled ----------------------
   A literal followed by @ ! C@ C! compiles as one access to that
   address, a comparison followed by IF WHILE or UNTIL as one test (and
   a literal before the comparison as an immediate operand), and a call
   just before ; or EXIT as a jump. Only code that runs straight
   through is ever rewritten: every word that marks or patches a branch
   target clears the record first (interp_line). */
enum { PK_NONE, PK_LIT, PK_CMP, PK_CALL };
enum { C_EQ = 1, C_NE, C_LT, C_GT, C_ULT, C_0EQ, C_0LT, C_0NE };
static uint8_t pk_kind, pk2_kind;
static uint16_t pk_at, pk_end, pk_val, pk2_at, pk2_end, pk2_val;

static void pk_note(uint8_t kind, uint16_t at, uint16_t val)
{
    pk2_kind = pk_kind;
    pk2_at = pk_at;
    pk2_end = pk_end;
    pk2_val = pk_val;
    pk_kind = kind;
    pk_at = at;
    pk_end = cp;
    pk_val = val;
}

void pk_clear(void) { pk_kind = pk2_kind = PK_NONE; }

/* the last thing compiled, if it is `kind` and ends here */
static uint8_t pk_last(uint8_t kind) { return pk_kind == kind && pk_end == cp; }

/* An instruction on the data stack's byte at X + off (off -4 to 3): op
   is its zero page,X opcode. In zero page that is what's written (off a
   byte: zero page wraps); with FORTH_DS_ABS (forth.h, inside X16 Logo)
   the absolute,X opcode (zero page,X + 8; STZ's is $9E) and the byte's
   address, DS_BASE + off. */
static void c_zx(uint8_t op, int8_t off)
{
#if defined(FORTH_DS_ABS)
    c8(op == STZ_ZX ? 0x9E : (uint8_t)(op + 8));
    c16((uint16_t)(DS_BASE + off));
#else
    c8(op);
    c8((uint8_t)off);
#endif
}
static uint8_t is_zx(uint8_t op) { return op == LDA_ZX || op == STA_ZX || op == STZ_ZX || op == ORA_ZX || op == CMP_ZX || op == SBC_ZX; }

void c_lit(uint16_t v)
{
    uint8_t lo = (uint8_t)v, hi = (uint8_t)(v >> 8);
    uint16_t at = cp;
    c8(DEX);
    c8(DEX);
    c8(LDA_I);
    c8(lo);
    c_zx(STA_ZX, 0);
    if (hi == 0) {
        c_zx(STZ_ZX, 1);
    } else {
        if (hi != lo) {
            c8(LDA_I);
            c8(hi);
        }
        c_zx(STA_ZX, 1);
    }
    pk_note(PK_LIT, at, v);
}

void c_call(uint16_t xt)
{
    uint8_t idx = (uint8_t)(xt >> 13);
    uint16_t a = xt_addr(xt), at = cp;
    c8(JSR);
    if (idx == cp_idx || a < kernel_top) {
        c16(a);
        pk_note(PK_CALL, at, 0);
    } else {
        c16((uint16_t)(uintptr_t)r_farcall);
        c8(DICT0 + idx);
        c16(a);
        pk_note(PK_NONE, at, 0);
    }
}

#define K(w) ((uint16_t)(uintptr_t)(w))

/* the comparisons, in C_ order, and the memory words */
static char *const cmp_words[] = {fk_eq, fk_ne, fk_lt, fk_gt, fk_ult, fk_0eq, fk_0lt, fk_0ne};
static char *const mem_words[] = {fk_fetch, fk_cfetch, fk_store, fk_cstore, fk_pstore};
static char *const mem_helpers[] = {r_fetch_ya, r_cfetch_ya, r_store_ya, r_cstore_ya, r_pstore_ya};
static char *const mem_helpers_p[] = {r_fetch_yap, r_cfetch_yap, r_store_yap, r_cstore_yap, r_pstore_yap};

/* `lit @` etc. below $A000: the code, with $FF k standing for the
   address plus k, and each zero page,X opcode followed by its offset
   (c_zx writes them) */
#define AD(k) 0xFF, k
static const uint8_t t_fetch[] = {DEX, DEX, LDA_A, AD(0), STA_ZX, 0, LDA_A, AD(1), STA_ZX, 1};
static const uint8_t t_cfetch[] = {DEX, DEX, LDA_A, AD(0), STA_ZX, 0, STZ_ZX, 1};
static const uint8_t t_store[] = {LDA_ZX, 0, STA_A, AD(0), LDA_ZX, 1, STA_A, AD(1), INX, INX};
static const uint8_t t_cstore[] = {LDA_ZX, 0, STA_A, AD(0), INX, INX};
static const uint8_t t_pstore[] = {CLC, LDA_ZX, 0, ADC_A, AD(0), STA_A, AD(0),
                                   LDA_ZX, 1, ADC_A, AD(1), STA_A, AD(1), INX, INX};
static const uint8_t *const mem_t[] = {t_fetch, t_cfetch, t_store, t_cstore, t_pstore};
static const uint8_t mem_n[] = {sizeof t_fetch, sizeof t_cfetch, sizeof t_store, sizeof t_cstore,
                                sizeof t_pstore};

static uint8_t find_k(char *const *t, uint8_t n, uint16_t a)
{
    uint8_t k;
    for (k = 0; k < n; k++)
        if (K(t[k]) == a)
            return k + 1;
    return 0;
}

/* `lit @` and the like (@ C@ ! C! +!): one access to the literal's address. Below
   $A000 it is ordinary RAM, read or written directly; above, the data
   bank, through a resident helper that maps it. Returns 0 if `a` isn't
   a memory word or no literal comes just before. */
__attribute__((noinline)) static uint8_t c_mem_fused(uint16_t a)
{
    uint16_t v = pk_val;
    uint8_t k = find_k(mem_words, 5, a), n;
    const uint8_t *t;
    if (!k || !pk_last(PK_LIT))
        return 0;
    k--;
    if (v >= 0xA000 && (v & 0x1FFF) == 0x1FFF && k != 1 && k != 3)
        return 0; /* a cell split across two pages: the word itself (r_split) */
    cp = pk_at;
    if (v >= 0xC000) {
        /* data space's pages 1 and 2: the bank into f_pg, then the
           address as the window at $A000 shows it */
        c8(LDA_I);
        c8((uint8_t)(DATA_BANK + (v >> 13) - 5));
        c8(STA_A);
        c16(K(f_pg));
        c8(LDY_I);
        c8((uint8_t)v);
        c8(LDA_I);
        c8((uint8_t)(((v >> 8) & 0x1F) | 0xA0));
        c8(JSR);
        c16(K(mem_helpers_p[k]));
    } else if (v >= 0xA000) { /* page 0: the one bank, as always */
        c8(LDY_I);
        c8((uint8_t)v);
        c8(LDA_I);
        c8((uint8_t)(v >> 8));
        c8(JSR);
        c16(K(mem_helpers[k]));
    } else {
        for (t = mem_t[k], n = mem_n[k]; n; n--, t++) {
            if (*t == 0xFF) {
                c16(v + *++t);
                n--;
            } else if (is_zx(*t)) {
                c_zx(*t, (int8_t)t[1]);
                t++;
                n--;
            } else {
                c8(*t);
            }
        }
    }
    pk_note(PK_NONE, cp, 0);
    return 1;
}

/* compile the word in hd */
void c_word(void)
{
    uint8_t f = hd.flags;
    if (f & F_LIT) {
        c_lit(hd.val);
    } else if (f & F_INLINE) {
        uint16_t a = xt_addr(hd.xt), at = cp;
        uint8_t n = hd.ilen, b = DICT0 + (uint8_t)(hd.xt >> 13);
        if (c_mem_fused(a))
            return;
        for (; n; n--, a++)
            c8(cb_peek(b, a)); /* the word's own code bank (a VALUE's) */
        pk_note(PK_CMP, at, find_k(cmp_words, 8, xt_addr(hd.xt)));
        if (!pk_val)
            pk_kind = PK_NONE;
    } else {
        c_call(hd.xt);
    }
}

/* The data stack check at a loop's back edge (11 bytes):
   cpx f_lim / bcc E / cpx #DSP0+1 / bcc OK / E: jsr r_ds_err / OK:
   f_lim (zero page) is DS_LOW, or $FF when the STOP key was pressed,
   so the loop stops there (forth.h; 2026-12-30: cpx #DS_LOW before, a
   cycle less) */
static void c_check(void)
{
    c8(CPX_ZP);
    c8((uint8_t)(uintptr_t)&f_lim);
    c8(BCC);
    c8(4);
    c8(CPX_I);
    c8(DSP0 + 1);
    c8(BCC);
    c8(3);
    c8(JSR);
    c16((uint16_t)(uintptr_t)r_ds_err);
}
#define CHECK_LEN 11

/* inx / inx / lda $fe,x / ora $ff,x: the flag just dropped, Z if 0 */
static void c_flag(void)
{
    c8(INX);
    c8(INX);
    c_zx(LDA_ZX, -2);
    c_zx(ORA_ZX, -1);
}

/* The fused tests, after the operands are dropped: a at $fe,x and b
   at $fc,x. Each ends with its branch-if-true; the last byte is the
   distance, filled in. With a literal for b, each `op $fc` or `op $fd`
   becomes `op #lo` or `op #hi` (the zero-page,X opcodes are the
   immediate ones plus $0C). */
static const uint8_t t_eq[] = {LDA_ZX, 0xFE, CMP_ZX, 0xFC, BNE, 6, LDA_ZX, 0xFF, CMP_ZX, 0xFD, BEQ, 0};
static const uint8_t t_ne[] = {LDA_ZX, 0xFE, CMP_ZX, 0xFC, BNE, 6, LDA_ZX, 0xFF, CMP_ZX, 0xFD, BNE, 0};
static const uint8_t t_lt[] = {LDA_ZX, 0xFE, CMP_ZX, 0xFC, LDA_ZX, 0xFF, SBC_ZX, 0xFD, BVC, 2, EOR_I, 0x80, BMI, 0};
static const uint8_t t_gt[] = {LDA_ZX, 0xFC, CMP_ZX, 0xFE, LDA_ZX, 0xFD, SBC_ZX, 0xFF, BVC, 2, EOR_I, 0x80, BMI, 0};
static const uint8_t t_ult[] = {LDA_ZX, 0xFE, CMP_ZX, 0xFC, LDA_ZX, 0xFF, SBC_ZX, 0xFD, BCC, 0};
static const uint8_t t_0eq[] = {LDA_ZX, 0xFE, ORA_ZX, 0xFF, BEQ, 0};
static const uint8_t t_0lt[] = {LDA_ZX, 0xFF, BMI, 0};
static const uint8_t t_0ne[] = {LDA_ZX, 0xFE, ORA_ZX, 0xFF, BNE, 0};
static const uint8_t *const test_t[] = {t_eq, t_ne, t_lt, t_gt, t_ult, t_0eq, t_0lt, t_0ne};
static const uint8_t test_n[] = {sizeof t_eq, sizeof t_ne, sizeof t_lt, sizeof t_gt,
                                 sizeof t_ult, sizeof t_0eq, sizeof t_0lt, sizeof t_0ne};

/* Pops a flag (or the operands of the comparison just compiled) and
   branches forward `skip` bytes if true; falls through if false. */
__attribute__((noinline)) static void c_test(uint8_t skip)
{
    uint8_t op, imm = 0, n, k, b;
    uint16_t v = 0;
    const uint8_t *t;
    if (!pk_last(PK_CMP)) {
        c_flag();
        c8(BNE);
        c8(skip);
        pk_clear();
        return;
    }
    op = (uint8_t)pk_val;
    cp = pk_at;
    if (op <= C_ULT && pk2_kind == PK_LIT && pk2_end == pk_at) {
        imm = 1; /* TOS against the literal */
        v = pk2_val;
        cp = pk2_at;
    }
    pk_clear();
    c8(INX);
    c8(INX);
    if (op <= C_ULT && !imm) {
        c8(INX);
        c8(INX);
    }
    t = test_t[op - 1];
    n = test_n[op - 1];
    uint16_t bpos = 0; /* = and <>'s first branch: its distance, filled in after */
    for (k = 0; k < n; k++) {
        b = t[k];
        if (k == n - 1) {
            c8(skip); /* the last branch's distance */
        } else if (is_zx(b)) { /* on a stack byte, its offset next */
            uint8_t o = t[++k];
            if (imm && (o == 0xFC || o == 0xFD)) { /* against the literal */
                c8((uint8_t)(b - 0x0C));       /* zero page,X - $0C: immediate */
                c8(o == 0xFC ? (uint8_t)v : (uint8_t)(v >> 8));
            } else {
                c_zx(b, (int8_t)o);
            }
        } else if (k == 4 && (op == C_EQ || op == C_NE)) {
            c8(BNE); /* the low bytes unequal: = false, <> true */
            bpos = cp;
            c8(0);
            k++;
        } else {
            c8(b);
        }
    }
    if (bpos) /* past the high bytes' test and its branch (for <>, on to the target) */
        cb_poke(DICT0 + cp_idx, bpos, (uint8_t)(cp - bpos - 1 + (op == C_NE ? skip : 0)));
}

/* ; and EXIT: a call just before becomes a jump. RECURSE's (a jsr
   r_rs_chk before it) makes the word a loop with no back edge: that
   check becomes the STOP key's, r_stop_chk (no stack grows now) */
static uint8_t c_tail(void)
{
    if (!pk_last(PK_CALL))
        return 0;
    uint8_t b = DICT0 + cp_idx;
    cb_poke(b, pk_at, JMP);
    if (cb_peek(b, pk_at - 3) == JSR && cb_peek(b, pk_at - 2) == (uint8_t)(uintptr_t)r_rs_chk &&
        cb_peek(b, pk_at - 1) == (uint8_t)((uintptr_t)r_rs_chk >> 8)) {
        cb_poke(b, pk_at - 2, (uint8_t)(uintptr_t)r_stop_chk);
        cb_poke(b, pk_at - 1, (uint8_t)((uintptr_t)r_stop_chk >> 8));
    }
    pk_clear();
    return 1;
}

/* a kernel word, compiled as c_word would (inline; = notes the
   comparison for the peephole) */
static void c_kword(char *w, char *end)
{
    hd.flags = F_INLINE;
    hd.xt = xt_of(0, (uint16_t)(uintptr_t)w);
    hd.ilen = (uint8_t)(end - w - 1); /* without the rts */
    c_word();
}

static void cs_push(uint8_t kind, uint16_t a)
{
    if (cs_n >= CS_MAX)
        f_abort(ERR_STRUCT);
    cs_kind[cs_n] = kind;
    cs_a[cs_n] = a;
    cs_leave[cs_n] = 0;
    cs_n++;
}

static uint16_t cs_pop(uint8_t kind)
{
    if (!cs_n || cs_kind[cs_n - 1] != kind)
        f_abort(ERR_STRUCT);
    return cs_a[--cs_n];
}

/* a jmp whose operand is patched later; returns the operand's address */
static uint16_t c_jmp_fwd(uint16_t link)
{
    uint16_t at;
    c8(JMP);
    at = cp;
    c16(link);
    return at;
}

static void c_loop_end(uint16_t start)
{
    uint16_t at;
    c_check();
    c8(JMP);
    c16(start);
    c8(DEY); /* the exit: pop the loop (Y = f_lsp here) */
    c8(STY_Z);
    c8((uint8_t)(uintptr_t)&f_lsp);
    /* patch the LEAVE and ?DO jumps to here */
    at = cs_leave[cs_n];
    while (at) {
        uint16_t next = peek16(at);
        patch16(at, cp);
        at = next;
    }
}

/* ---- the words written in C -------------------------------------------- */

/* [IF] [ELSE] [THEN] while skipping: count the [IF]s inside, and stop
   at the [ELSE] or [THEN] that matches (Forth 2012's reference
   version). Nothing skipped is looked up. */
static uint8_t is_name(const char *s, uint8_t len, const char *n)
{
    uint8_t k;
    for (k = 0; k < len; k++)
        if (!n[k] || lower((uint8_t)s[k]) != (uint8_t)n[k])
            return 0;
    return !n[k];
}

static void skip_word(const char *s, uint8_t len)
{
    if (is_name(s, len, BSTR("[if]"))) /* BSTR: in bank 1, not resident */
        skip++;
    else if (is_name(s, len, BSTR("[else]")) && skip == 1)
        skip = 0;
    else if (is_name(s, len, BSTR("[then]")))
        skip--;
}

BANKED_ENTRY void sys_dispatch(uint8_t id)
{
    const char *s;
    uint8_t len;
    uint16_t v;
    /* Only these read the peephole's record; anything else may mark a
       branch target. Here rather than in interp_line, as POSTPONE's
       code calls these words through f_sys. */
    if (id != S_IF && id != S_WHILE && id != S_UNTIL && id != S_SEMI && id != S_EXIT &&
        id != S_PAREN && id != S_BACKSLASH)
        pk_clear();
    switch (id) {
    case S_COLON:
    case S_NONAME: /* :NONAME: no name and no header; its xt goes on the stack */
        if (state)
            f_abort(ERR_STRUCT);
        if (id == S_COLON)
            len = need_name(&s);
        code_room(1024);
        def_cp = cp;
        def_idx = cp_idx;
        def_nnames = nnames;
        cr_word = NO_WORD;
        def_xt = xt_of(cp_idx, cp);
        if (id == S_COLON) {
            def_word = add_header(s, len, def_xt, F_HIDDEN, 0, 0);
        } else {
            def_word = NO_WORD;
            push(def_xt);
        }
        cs_n = 0;
        state = 0xFFFF;
        break;
    case S_SEMI:
        if (cs_n) {
            name_to_err(BSTR(";"), 1);
            f_abort(ERR_STRUCT);
        }
        if (!c_tail())
            c8(RTS);
        pk_clear();
        if (def_word != NO_WORD)
            hdr_flags(def_word, 0, F_HIDDEN);
        state = 0;
        break;
    case S_LITERAL:
        c_lit(pop());
        break;
    case S_IF:
        c_test(3);
        cs_push(CS_IF, c_jmp_fwd(0));
        break;
    case S_WHILE: { /* ( dest -- orig dest ) */
        uint16_t j;
        c_test(3);
        j = c_jmp_fwd(0);
        v = cs_pop(CS_BEGIN);
        cs_push(CS_IF, j);
        cs_push(CS_BEGIN, v);
        break;
    }
    case S_ELSE:
        v = cs_pop(CS_IF);
        cs_push(CS_IF, c_jmp_fwd(0));
        patch16(v, cp);
        break;
    case S_THEN:
        patch16(cs_pop(CS_IF), cp);
        break;
    /* CASE ... x OF ... ENDOF ... ENDCASE. OF is OVER = IF DROP (fused
       by the peephole); each ENDOF jumps to after ENDCASE's DROP, the
       jumps linked through their operands in the CASE's cs_a. */
    case S_CASE:
        cs_push(CS_CASE, 0);
        break;
    case S_OF:
        c_kword(fk_over, fk_over_end);
        c_kword(fk_eq, fk_eq_end);
        c_test(3);
        cs_push(CS_OF, c_jmp_fwd(0));
        c_kword(fk_drop, fk_drop_end);
        break;
    case S_ENDOF:
        v = cs_pop(CS_OF);
        if (!cs_n || cs_kind[cs_n - 1] != CS_CASE)
            f_abort(ERR_STRUCT);
        cs_a[cs_n - 1] = c_jmp_fwd(cs_a[cs_n - 1]);
        patch16(v, cp);
        break;
    case S_ENDCASE:
        c_kword(fk_drop, fk_drop_end);
        for (v = cs_pop(CS_CASE); v;) {
            uint16_t next = peek16(v);
            patch16(v, cp);
            v = next;
        }
        break;
    case S_BEGIN:
        cs_push(CS_BEGIN, cp);
        break;
    case S_AHEAD: /* a forward jump, resolved by THEN */
        cs_push(CS_IF, c_jmp_fwd(0));
        break;
    case S_CSPICK:   /* ( u -- ): the control-flow entry u down, copied on top */
    case S_CSROLL: { /* ( u -- ): it moves to the top */
        uint8_t u = (uint8_t)pop(), k, kind;
        uint16_t a, lv;
        if (u >= cs_n)
            f_abort(ERR_STRUCT);
        k = cs_n - 1 - u;
        kind = cs_kind[k];
        a = cs_a[k];
        lv = cs_leave[k];
        if (id == S_CSROLL) {
            for (; k + 1 < cs_n; k++) {
                cs_kind[k] = cs_kind[k + 1];
                cs_a[k] = cs_a[k + 1];
                cs_leave[k] = cs_leave[k + 1];
            }
            cs_n--;
        }
        cs_push(kind, a);
        cs_leave[cs_n - 1] = lv;
        break;
    }
    case S_UNTIL:
        v = cs_pop(CS_BEGIN);
        c_test(CHECK_LEN + 3);
        c_check();
        c8(JMP);
        c16(v);
        break;
    case S_AGAIN:
        v = cs_pop(CS_BEGIN);
        c_check();
        c8(JMP);
        c16(v);
        break;
    case S_REPEAT: /* AGAIN, then THEN */
        v = cs_pop(CS_BEGIN);
        c_check();
        c8(JMP);
        c16(v);
        patch16(cs_pop(CS_IF), cp);
        break;
    case S_DO:
        c8(JSR);
        c16((uint16_t)(uintptr_t)fk_do);
        cs_push(CS_DO, cp);
        break;
    case S_QDO: {
        uint16_t skip;
        c8(JSR);
        c16((uint16_t)(uintptr_t)fk_qdo);
        c8(BNE);
        c8(3);
        skip = c_jmp_fwd(0);
        cs_push(CS_DO, cp);
        cs_leave[cs_n - 1] = skip;
        break;
    }
    case S_LOOP: {
        uint16_t lo = (uint16_t)(uintptr_t)lp_clo;
        v = cs_pop(CS_DO);
        c8(LDY_Z);
        c8((uint8_t)(uintptr_t)&f_lsp);
        c8(CLC);
        c8(LDA_AY);
        c16(lo);
        c8(ADC_I);
        c8(1);
        c8(STA_AY);
        c16(lo);
        c8(LDA_AY);
        c16(lo + 16);
        c8(ADC_I);
        c8(0);
        c8(STA_AY);
        c16(lo + 16);
        c8(BVS);
        c8(CHECK_LEN + 3);
        c_loop_end(v);
        break;
    }
    case S_PLOOP:
        v = cs_pop(CS_DO);
        c8(JSR);
        c16((uint16_t)(uintptr_t)fk_ploop);
        c8(BVS);
        c8(CHECK_LEN + 3);
        c_loop_end(v);
        break;
    case S_LEAVE: {
        int8_t k;
        for (k = (int8_t)cs_n - 1; k >= 0 && cs_kind[k] != CS_DO; k--)
            ;
        if (k < 0)
            f_abort(ERR_STRUCT);
        c8(DEC_Z);
        c8((uint8_t)(uintptr_t)&f_lsp);
        cs_leave[k] = c_jmp_fwd(cs_leave[k]);
        break;
    }
    case S_EXIT:
        if (!c_tail())
            c8(RTS);
        break;
    case S_RECURSE:
        c8(JSR);
        c16((uint16_t)(uintptr_t)r_rs_chk);
        c_call(def_xt);
        break;
    case S_PAREN: /* in a file, a comment may go on over lines (File set) */
        for (;;) {
            parse_to(')', &s);
            if ((tin && tib[tin - 1] == ')') || !src_id || src_id == 0xFFFF || !refill())
                break;
        }
        break;
    case S_BACKSLASH:
        tin = tlen;
        break;
    case S_POSTPONE_RT:
        hdr_get(pop());
        c_word();
        break;
    case S_COMPILEC:
        c_call(pop());
        break;
    case S_BIF:
        if (!pop())
            skip = 1;
        break;
    case S_BELSE:
        skip = 1;
        break;
    case S_BTHEN:
        break;
    case S_LBRACKET:
        state = 0;
        break;
    case S_RBRACKET:
        state = 0xFFFF;
        break;
    }
}

/* ---- the outer interpreter --------------------------------------------- */

static void check_depth(void)
{
    if (f_dsp > DSP0)
        f_abort(ERR_DSUNDER);
    if (f_dsp < DS_LOW)
        f_abort(ERR_DSOVER);
}

BANKED_ENTRY void interp_line(void)
{
    const char *s;
    uint8_t len, f, dbl;
    int16_t i;
    uint32_t v;
    tin = 0;
    while ((len = parse_name(&s)) != 0) {
        if (skip) {
            skip_word(s, len);
            continue;
        }
        i = find(s, len);
        if (i >= 0) {
            f = hd.flags;
            if (state && !(f & F_IMM)) {
                c_word();
            } else if (!state && (f & F_CONLY)) {
                name_to_err(s, len);
                f_abort(ERR_CONLY);
            } else if (f & F_SYS) {
                uint8_t id = (uint8_t)hd.val;
                if (hd.val >= X16_ID) { /* the X16's words (f_x16's) */
                    pk_clear();
                    forth_x16_word(id); /* the program's (FORTH.PRG: fmain.c) */
                } else if (id >= S5_FIRST) {
                    pk_clear();
                    sys5_far(id);
                } else if (id >= S3_FIRST) {
                    pk_clear();
                    sys3_far(id);
                } else if (id >= S4_FIRST) {
                    sys4_far(id); /* clears the peephole itself */
                } else if (id >= S2_FIRST) {
                    pk_clear();
                    sys2_far(id);
                } else {
                    sys_dispatch(id); /* clears the peephole as needed */
                }
            } else if (f & F_LIT) {
                push(hd.val);
            } else {
                uint8_t r;
                pk_clear();
                r = forth_execute(hd.xt);
                if (r)
                    f_abort(r);
                check_depth();
            }
        } else if (number(s, len, &v, &dbl)) {
            if (state) {
                c_lit((uint16_t)v);
                if (dbl)
                    c_lit((uint16_t)(v >> 16));
            } else {
                push((uint16_t)v);
                if (dbl)
                    push((uint16_t)(v >> 16));
            }
        } else {
            undefined(s, len);
        }
    }
}

