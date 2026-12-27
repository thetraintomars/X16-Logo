/* sys.c — the Forth prototype's outer interpreter and compiler, and
   the words written in C. Runs in bank SYS_BANK; reaches the code and
   data banks only through main.c's helpers.

   Compiled code is subroutine threaded: a call is a jsr (or, to a word
   in another code bank, jsr r_farcall with the bank and address after
   it), small primitives are copied inline, and numbers, constants and
   variables compile as code that pushes the value. */
#pragma clang section text = ".bank1.text" rodata = ".bank1.rodata"

#include <cbm.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"

/* kernel.s: what the compiler calls */
extern char w_do[], w_qdo[], w_ploop[];
extern char w_fetch[], w_store[], w_cfetch[], w_cstore[], w_eq[], w_ne[],
    w_lt[], w_gt[], w_ult[], w_0eq[], w_0lt[], w_0ne[], w_pstore[];
/* resident.s: @ ! C@ C! on a fixed data-bank address in Y (low) and A */
extern char r_fetch_ya[], r_store_ya[], r_cfetch_ya[], r_cstore_ya[], r_pstore_ya[];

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

uint8_t state;           /* 0 interpreting, 1 compiling */
uint8_t tin;             /* the parse position in tib */
uint16_t nwords, nnames;
uint8_t cp_idx;          /* the code bank being compiled into */
uint16_t cp;             /* the next byte there */
uint16_t kernel_top;     /* the kernel and stubs: in every bank */
uint16_t dp;             /* data space's next byte */
uint16_t base_addr;      /* BASE's cell */
uint16_t def_word;       /* the word being defined */
uint16_t def_cp;         /* to undo it after an error */
uint8_t def_idx;
uint16_t def_nnames;


/* the control-flow stack, while compiling */
#define CS_MAX 16
enum { CS_IF, CS_BEGIN, CS_WHILE, CS_DO };
static uint8_t cs_n;
static uint8_t cs_kind[CS_MAX];
static uint16_t cs_a[CS_MAX];   /* a jmp operand to patch, or a target */
static uint16_t cs_leave[CS_MAX]; /* DO: the LEAVE operands, linked */

/* ---- the data stack, from C ------------------------------------------- */

static void push(uint16_t v)
{
    uint8_t x = f_dsp - 2;
    if (x < DS_LOW)
        f_abort(ERR_DSOVER);
    *(uint16_t *)(uintptr_t)x = v;
    f_dsp = x;
}

static uint16_t pop(void)
{
    uint8_t x = f_dsp;
    if (x > DSP0 - 2)
        f_abort(ERR_DSUNDER);
    f_dsp = x + 2;
    return *(uint16_t *)(uintptr_t)x;
}

/* ---- output ------------------------------------------------------------ */

static uint8_t base(void) { return d_peek(base_addr); }

static void emit(char c) { cbm_k_chrout((uint8_t)c); }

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

static uint8_t lower(uint8_t c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

/* ---- parsing ----------------------------------------------------------- */

static uint8_t parse_name(const char **s)
{
    uint8_t start;
    while (tin < tlen && (uint8_t)tib[tin] <= ' ')
        tin++;
    start = tin;
    while (tin < tlen && (uint8_t)tib[tin] > ' ')
        tin++;
    *s = &tib[start];
    return tin - start;
}

static uint8_t parse_to(char delim, const char **s)
{
    uint8_t start = tin, len;
    while (tin < tlen && tib[tin] != delim)
        tin++;
    len = tin - start;
    if (tin < tlen)
        tin++; /* past the delimiter */
    *s = &tib[start];
    return len;
}

static uint8_t need_name(const char **s)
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

__attribute__((noinline)) static void c8(uint8_t b)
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
static void code_room(uint16_t room)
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

static void pk_clear(void) { pk_kind = pk2_kind = PK_NONE; }

/* the last thing compiled, if it is `kind` and ends here */
static uint8_t pk_last(uint8_t kind) { return pk_kind == kind && pk_end == cp; }

static void c_lit(uint16_t v)
{
    uint8_t lo = (uint8_t)v, hi = (uint8_t)(v >> 8);
    uint16_t at = cp;
    c8(DEX);
    c8(DEX);
    c8(LDA_I);
    c8(lo);
    c8(STA_ZX);
    c8(0);
    if (hi == 0) {
        c8(STZ_ZX);
    } else {
        if (hi != lo) {
            c8(LDA_I);
            c8(hi);
        }
        c8(STA_ZX);
    }
    c8(1);
    pk_note(PK_LIT, at, v);
}

static void c_call(uint16_t xt)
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
static char *const cmp_words[] = {w_eq, w_ne, w_lt, w_gt, w_ult, w_0eq, w_0lt, w_0ne};
static char *const mem_words[] = {w_fetch, w_cfetch, w_store, w_cstore, w_pstore};
static char *const mem_helpers[] = {r_fetch_ya, r_cfetch_ya, r_store_ya, r_cstore_ya, r_pstore_ya};

/* `lit @` etc. below $A000: the code, with $FF k standing for the
   address plus k */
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
    cp = pk_at;
    if (v >= 0xA000) {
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
            } else {
                c8(*t);
            }
        }
    }
    pk_note(PK_NONE, cp, 0);
    return 1;
}

static void c_word(uint16_t i)
{
    uint8_t f = h_flags[i];
    if (f & F_LIT) {
        c_lit(h_val[i]);
    } else if (f & F_INLINE) {
        uint16_t a = xt_addr(h_xt[i]), at = cp;
        uint8_t n = h_ilen[i];
        if (c_mem_fused(a))
            return;
        for (; n; n--, a++)
            c8(cb_peek(DICT0, a));
        pk_note(PK_CMP, at, find_k(cmp_words, 8, xt_addr(h_xt[i])));
        if (!pk_val)
            pk_kind = PK_NONE;
    } else {
        c_call(h_xt[i]);
    }
}

/* The data stack check at a loop's back edge (11 bytes):
   cpx #DS_LOW / bcc E / cpx #DSP0+1 / bcc OK / E: jsr r_ds_err / OK: */
static void c_check(void)
{
    c8(CPX_I);
    c8(DS_LOW);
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
    c8(LDA_ZX);
    c8(0xFE);
    c8(ORA_ZX);
    c8(0xFF);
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
    for (k = 0; k < n; k++) {
        b = t[k];
        if (k == n - 1)
            b = skip;
        else if (k == 5 && op == C_NE)
            b += skip; /* the first byte unequal: true */
        else if (imm && (b == 0xFC || b == 0xFD) && k) {
            cb_poke(DICT0 + cp_idx, cp - 1, t[k - 1] - 0x0C);
            b = b == 0xFC ? (uint8_t)v : (uint8_t)(v >> 8);
        }
        c8(b);
    }
}

/* ; and EXIT: a call just before becomes a jump */
static uint8_t c_tail(void)
{
    if (!pk_last(PK_CALL))
        return 0;
    cb_poke(DICT0 + cp_idx, pk_at, JMP);
    pk_clear();
    return 1;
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

/* a word whose code pushes `v`: CONSTANT, VARIABLE, CREATE */
static void def_lit_word(uint16_t v)
{
    const char *s;
    uint8_t len = need_name(&s);
    uint16_t xt;
    code_room(16);
    xt = xt_of(cp_idx, cp);
    c_lit(v);
    c8(RTS);
    add_header(s, len, xt, F_LIT, v, 0);
}

static uint16_t data_take(uint16_t n)
{
    uint16_t a = dp;
    if ((uint32_t)dp + n > DATA_END)
        f_abort(ERR_DATAFULL);
    dp += n;
    return a;
}

static void type(uint16_t a, uint16_t n)
{
    for (; n; n--)
        emit((char)d_peek(a++));
}

/* ." and .( : print now, or compile the string into data space and
   code that types it */
static void dot_string(char delim)
{
    const char *s;
    uint8_t len = parse_to(delim, &s), k;
    if (!state || delim == ')') {
        for (k = 0; k < len; k++)
            emit(s[k]);
        return;
    }
    {
        uint16_t a = data_take(len);
        for (k = 0; k < len; k++)
            d_poke(a + k, (uint8_t)s[k]);
        c_lit(a);
        c_lit(len);
        c8(LDA_I);
        c8(S_TYPE);
        c8(JSR);
        c16((uint16_t)(uintptr_t)f_sys);
    }
}

BANKED_ENTRY void sys_dispatch(uint8_t id)
{
    const char *s;
    uint8_t len;
    uint16_t v;
    switch (id) {
    case S_DOT:
        print_n_far((int16_t)pop());
        break;
    case S_UDOT:
        print_u_far(pop());
        break;
    case S_DDOT:
        v = pop();
        print_n_far((int32_t)((uint32_t)v << 16 | pop()));
        break;
    case S_DOTS: {
        uint8_t x;
        emit('<');
        print_u_far((DSP0 - f_dsp) / 2);
        emit('>');
        emit(' ');
        for (x = DSP0 - 2; x >= f_dsp && x < DSP0; x -= 2)
            print_n_far(*(int16_t *)(uintptr_t)x);
        break;
    }
    case S_CR:
        emit('\r');
        break;
    case S_SPACE:
        emit(' ');
        break;
    case S_SPACES:
        for (v = pop(); (int16_t)v > 0; v--)
            emit(' ');
        break;
    case S_TYPE:
        v = pop();
        type(pop(), v);
        break;
    case S_COLON:
        if (state)
            f_abort(ERR_STRUCT);
        len = need_name(&s);
        code_room(1024);
        def_cp = cp;
        def_idx = cp_idx;
        def_nnames = nnames;
        def_word = add_header(s, len, xt_of(cp_idx, cp), F_HIDDEN, 0, 0);
        cs_n = 0;
        state = 1;
        break;
    case S_SEMI:
        if (cs_n) {
            name_to_err(";", 1);
            f_abort(ERR_STRUCT);
        }
        if (!c_tail())
            c8(RTS);
        pk_clear();
        h_flags[def_word] &= ~F_HIDDEN;
        state = 0;
        break;
    case S_CONSTANT:
        def_lit_word(pop());
        break;
    case S_VARIABLE:
        v = data_take(2);
        d_poke(v, 0);
        d_poke(v + 1, 0);
        def_lit_word(v);
        break;
    case S_CREATE:
        def_lit_word(dp);
        break;
    case S_ALLOT:
        data_take(pop());
        break;
    case S_COMMA:
        v = pop();
        {
            uint16_t a = data_take(2);
            d_poke(a, (uint8_t)v);
            d_poke(a + 1, (uint8_t)(v >> 8));
        }
        break;
    case S_CCOMMA:
        d_poke(data_take(1), (uint8_t)pop());
        break;
    case S_HERE:
        push(dp);
        break;
    case S_TICK:
    case S_BTICK: {
        int16_t i;
        len = need_name(&s);
        i = find(s, len);
        if (i < 0) {
            name_to_err(s, len);
            f_abort(ERR_UNDEF);
        }
        if (id == S_TICK)
            push(h_xt[i]);
        else
            c_lit(h_xt[i]);
        break;
    }
    case S_IMMEDIATE:
        h_flags[nwords - 1] |= F_IMM;
        break;
    case S_LITERAL:
        c_lit(pop());
        break;
    case S_IF:
    case S_WHILE:
        c_test(3);
        cs_push(id == S_IF ? CS_IF : CS_WHILE, c_jmp_fwd(0));
        break;
    case S_ELSE:
        v = cs_pop(CS_IF);
        cs_push(CS_IF, c_jmp_fwd(0));
        patch16(v, cp);
        break;
    case S_THEN:
        patch16(cs_pop(CS_IF), cp);
        break;
    case S_BEGIN:
        cs_push(CS_BEGIN, cp);
        break;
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
    case S_REPEAT: {
        uint16_t w = cs_pop(CS_WHILE);
        v = cs_pop(CS_BEGIN);
        c_check();
        c8(JMP);
        c16(v);
        patch16(w, cp);
        break;
    }
    case S_DO:
        c8(JSR);
        c16((uint16_t)(uintptr_t)w_do);
        cs_push(CS_DO, cp);
        break;
    case S_QDO: {
        uint16_t skip;
        c8(JSR);
        c16((uint16_t)(uintptr_t)w_qdo);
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
        c16((uint16_t)(uintptr_t)w_ploop);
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
        c_call(h_xt[def_word]);
        break;
    case S_PAREN:
        parse_to(')', &s);
        break;
    case S_BACKSLASH:
        tin = tlen;
        break;
    case S_DOTQ:
        dot_string('"');
        break;
    case S_DOTPAREN:
        dot_string(')');
        break;
    case S_DECIMAL:
        d_poke(base_addr, 10);
        break;
    case S_HEX:
        d_poke(base_addr, 16);
        break;
    case S_WORDS:
        words_far();
        break;
    case S_BYE:
        bye_flag = 1;
        tin = tlen;
        break;
    case S_DEPTH:
        push((DSP0 - f_dsp) / 2);
        break;
    case S_CHAR:
    case S_BCHAR:
        len = need_name(&s);
        if (id == S_CHAR)
            push((uint8_t)s[0]);
        else
            c_lit((uint8_t)s[0]);
        break;
    case S_LBRACKET:
        state = 0;
        break;
    case S_RBRACKET:
        state = 1;
        break;
    case S_ABORT:
        f_abort(ERR_ABORT);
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
        i = find(s, len);
        if (i >= 0) {
            f = h_flags[i];
            if (state && !(f & F_IMM)) {
                c_word((uint16_t)i);
            } else if (!state && (f & F_CONLY)) {
                name_to_err(s, len);
                f_abort(ERR_CONLY);
            } else if (f & F_SYS) {
                uint8_t id = (uint8_t)h_val[i];
                /* only these read the peephole's record; anything else
                   may mark a branch target */
                if (id != S_IF && id != S_WHILE && id != S_UNTIL && id != S_SEMI &&
                    id != S_EXIT && id != S_PAREN && id != S_BACKSLASH)
                    pk_clear();
                sys_dispatch(id);
            } else if (f & F_LIT) {
                push(h_val[i]);
            } else {
                uint8_t r;
                pk_clear();
                r = forth_execute(h_xt[i]);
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
            name_to_err(s, len);
            f_abort(ERR_UNDEF);
        }
    }
}

