/* sys3.c — the Forth prototype's third system bank: the words written
   in C that don't compile code or parse (output, data space, BASE,
   WORDS, ...), numbered from S3_FIRST. Compiled code reaches them
   through f_sys, the interpreter through main.c's sys3_far. New words
   that only work on the stacks and memory belong here. */
#pragma clang section text = ".fsys3.text" rodata = ".fsys3.rodata"

#include <cbm.h>
#include <cx16.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"
#include "console.h" /* x16-kit/console: ACCEPT's line */

static void emit(char c) { f_putc((uint8_t)c); } /* (fcon.c: the console) */

static void type(uint16_t a, uint16_t n)
{
    for (; n; n--)
        emit((char)d_peek(a++));
}

/* >BODY: the data address a CREATE word pushes, read back from its
   code, which starts with sys.c's c_lit: dex dex lda #lo sta 0,x, then
   stz 1,x (high byte 0), sta 1,x (high = low) or lda #hi sta 1,x */
static uint16_t to_body(uint16_t xt)
{
    uint8_t b = DICT0 + (uint8_t)(xt >> 13), lo, op;
    uint16_t a = (xt & 0x1FFF) | 0xA000;
    if (cb_peek(b, a) != 0xCA || cb_peek(b, a + 1) != 0xCA || cb_peek(b, a + 2) != 0xA9)
        f_abort(ERR_NOTCREATE);
    lo = cb_peek(b, a + 3);
    /* then sta 0,x: 2 bytes in zero page, 3 absolute,X (FORTH_DS_ABS,
       forth.h; sys.c c_zx) */
#if defined(FORTH_DS_ABS)
#define ZX_N 3
#define STZ_X 0x9E
#define STA_X 0x9D
#else
#define ZX_N 2
#define STZ_X 0x74
#define STA_X 0x95
#endif
    op = cb_peek(b, a + 4 + ZX_N);
    if (op == STZ_X) /* stz 1,x */
        return lo;
    if (op == STA_X) /* sta 1,x */
        return lo | (uint16_t)lo << 8;
    return lo | (uint16_t)cb_peek(b, a + 5 + ZX_N) << 8; /* lda #hi */
}

/* (does), from r_does: CREATE's newest word now pushes its data address
   and goes on to the DOES> part (xt d): its rts becomes jmp d in the same
   code bank, else jsr r_farcall / bank / address / rts (CREATE left the
   room). It is called from now on, no longer compiled as its literal. */
static void do_does(uint16_t d)
{
    uint8_t b = DICT0 + cr_idx, db = DICT0 + (uint8_t)(d >> 13);
    uint16_t at = cr_rts, a = (d & 0x1FFF) | 0xA000;
    if (cr_word == NO_WORD || cr_word != nwords - 1)
        f_abort(ERR_NOTCREATE);
    if (db == b) {
        cb_poke(b, at++, 0x4C); /* jmp */
    } else {
        cb_poke(b, at++, 0x20); /* jsr r_farcall */
        cb_poke(b, at++, (uint8_t)(uintptr_t)r_farcall);
        cb_poke(b, at++, (uint8_t)((uintptr_t)r_farcall >> 8));
        cb_poke(b, at++, db);
    }
    cb_poke(b, at++, (uint8_t)a);
    cb_poke(b, at++, (uint8_t)(a >> 8));
    cb_poke(b, at, 0x60); /* rts (after the far call; spare after jmp) */
    hdr_flags(cr_word, 0, F_LIT);
}

/* ---- pictured numbers: <# # #S #> HOLD HOLDS SIGN, and . U. D. .R U.R .S
   The digits are made right to left, from the buffer's end down to hld;
   the buffer is data space's, at HOLD_ADDR (forth.h), as <# #> gives
   Forth its address. */
static uint8_t hld = HOLD_MAX;

static void hold(char c)
{
    if (!hld)
        f_abort(ERR_PICTURE);
    d_poke((uint16_t)(HOLD_ADDR + --hld), (uint8_t)c);
}

/* ud's last digit in BASE into the picture; returns ud / BASE. Short
   division a byte at a time, as BASE fits a byte: 32-bit / and % would
   each link a library routine of about 340 resident bytes. */
static uint32_t digit(uint32_t u)
{
    uint8_t b = (uint8_t)d_peek(base_addr), k;
    uint8_t *p = (uint8_t *)&u; /* little-endian: p[3] is the top byte */
    uint16_t r = 0;
    if (b < 2 || b > 36)
        b = 10;
    for (k = 4; k--;) {
        r = r << 8 | p[k];
        p[k] = (uint8_t)(r / b);
        r %= b;
    }
    hold((char)(r < 10 ? '0' + r : 'A' - 10 + r));
    return u;
}

/* a double: high cell on top */
static uint32_t pop_ud(void)
{
    uint16_t hi = pop();
    return (uint32_t)hi << 16 | pop();
}

static void push_ud(uint32_t u)
{
    push((uint16_t)u);
    push((uint16_t)(u >> 16));
}

/* u (with a - if neg), right-aligned in w columns, then a space if sp */
static void show(uint32_t u, uint8_t neg, uint8_t w, uint8_t sp)
{
    uint8_t k;
    hld = HOLD_MAX;
    do
        u = digit(u);
    while (u);
    if (neg)
        hold('-');
    for (k = HOLD_MAX - hld; k < w; k++)
        emit(' ');
    for (k = hld; k < HOLD_MAX; k++)
        emit((char)d_peek((uint16_t)(HOLD_ADDR + k)));
    if (sp)
        emit(' ');
}

/* a signed number, as show */
static void show_n(int32_t v, uint8_t w, uint8_t sp)
{
    if (v < 0)
        show((uint32_t)-v, 1, w, sp);
    else
        show((uint32_t)v, 0, w, sp);
}

/* DEFER! ( xt2 xt1 -- ): DEFER word xt1 now runs xt2: its first 7 bytes
   become jmp xt2 (the same code bank, or the kernel, in every bank) or
   jsr r_farcall / bank / address / rts, and bytes 7-8 keep xt2 for
   DEFER@. */
static void defer_store(uint16_t d, uint16_t t)
{
    uint8_t b = DICT0 + (uint8_t)(d >> 13), tb = DICT0 + (uint8_t)(t >> 13);
    uint16_t at = (d & 0x1FFF) | 0xA000, ta = (t & 0x1FFF) | 0xA000;
    if (tb == b || ta < kernel_top) {
        cb_poke(b, at, 0x4C); /* jmp */
    } else {
        cb_poke(b, at, 0x20); /* jsr r_farcall */
        cb_poke(b, at + 1, (uint8_t)(uintptr_t)r_farcall);
        cb_poke(b, at + 2, (uint8_t)((uintptr_t)r_farcall >> 8));
        cb_poke(b, at + 3, tb);
        at += 3;
    }
    cb_poke(b, at + 1, (uint8_t)ta);
    cb_poke(b, at + 2, (uint8_t)(ta >> 8));
    cb_poke(b, at + 3, 0x60); /* rts (after the far call) */
    at = (d & 0x1FFF) | 0xA000;
    cb_poke(b, at + 7, (uint8_t)t);
    cb_poke(b, at + 8, (uint8_t)(t >> 8));
}

/* ---- memory: d_peek / d_poke reach both ordinary RAM and the data bank */

static void d_poke16(uint16_t a, uint16_t v)
{
    d_poke(a, (uint8_t)v);
    d_poke(a + 1, (uint8_t)(v >> 8));
}

/* MOVE: n bytes from a to b, copying from the end when b is above a, so
   overlapping areas come out right */
static void move(uint16_t a, uint16_t b, uint16_t n)
{
    if (b > a)
        while (n--)
            d_poke(b + n, d_peek(a + n));
    else
        for (; n; n--)
            d_poke(b++, d_peek(a++));
}

/* WORD ( char -- c-addr ): skip leading delimiters, then parse up to the
   next one, as a counted string at HERE (transient: HERE doesn't move).
   With BL as the delimiter, any control character counts as a blank. */
static uint8_t is_delim(uint8_t c, uint8_t d) { return d == ' ' ? c <= ' ' : c == d; }

/* WORD PARSE PARSE-NAME: from >IN (skipping leading delimiters if
   `skip`) up to the next delimiter, which is consumed; returns the
   length, the start in *start */
static uint8_t scan(uint8_t d, uint8_t skip, uint8_t *start)
{
    uint8_t n;
    while (skip && tin < tlen && is_delim((uint8_t)tib[tin], d))
        tin++;
    *start = (uint8_t)tin;
    while (tin < tlen && !is_delim((uint8_t)tib[tin], d))
        tin++;
    n = (uint8_t)tin - *start;
    if (tin < tlen)
        tin++; /* past the delimiter */
    return n;
}

/* after MARKER put the places back: was a (in either) made since? */
static bool since(uint16_t a)
{
    bool fast = a >= FAST_START && a < FAST_TOP;
    uint16_t next = fast == (bool)dp_fast ? dp : dp_other;
    return a && a >= next;
}

static uint16_t word(uint8_t d)
{
    uint8_t start, n = scan(d, 1, &start), k;
    if ((uint32_t)dp + n + 1 > DP_TOP)
        f_abort(ERR_DATAFULL);
    d_poke(dp, n);
    for (k = 0; k < n; k++)
        d_poke(dp + 1 + k, (uint8_t)tib[start + k]);
    return dp;
}

/* FIND ( c-addr -- c-addr 0 | xt 1 | xt -1 ): 1 for an immediate word */
static void find_counted(uint16_t a)
{
    char name[NAMEMAX];
    uint8_t n = d_peek(a), k;
    if (n <= NAMEMAX) {
        for (k = 0; k < n; k++)
            name[k] = (char)d_peek(a + 1 + k);
        if (find(name, n) >= 0) {
            push(hd.xt);
            push(hd.flags & F_IMM ? 1 : 0xFFFF);
            return;
        }
    }
    push(a);
    push(0);
}

/* >NUMBER ( ud addr u -- ud addr u ): digits in BASE added to ud, up to
   the first character that isn't one */
static void to_number(void)
{
    uint16_t u = pop(), a = pop();
    uint32_t ud = pop_ud();
    uint8_t b = (uint8_t)d_peek(base_addr);
    for (; u; u--, a++) {
        uint8_t c = d_peek(a), v;
        if (c >= '0' && c <= '9')
            v = c - '0';
        else if ((c | 0x20) >= 'a' && (c | 0x20) <= 'z')
            v = (c | 0x20) - 'a' + 10;
        else
            break;
        if (v >= b)
            break;
        ud = ud * b + v;
    }
    push_ud(ud);
    push(a);
    push(u);
}

/* ACCEPT ( addr n -- n ): a line from the keyboard (the screen editor's),
   at most n characters kept. The test build reads the test file's next
   line instead, as the file stands in for the keyboard (the suite's
   ACCEPT test). */
static uint16_t accept(uint16_t a, uint16_t max)
{
    uint16_t n = 0;
    uint8_t c;
#if defined(FORTH_TEST_FILE)
    cbm_k_chkin(2);
    for (;;) {
        c = cbm_k_chrin();
        if (cbm_k_readst() & 0x40) /* the end of the file */
            break;
        if (c == 13 || c == 10)
            break;
        if (n < max)
            d_poke(a + n++, c);
    }
    cbm_k_clrch();
#else
    {
#if defined(FORTH_IN_LOGO)
        extern char forth_accept_line[TIBMAX]; /* in Logo's REPL line (the Makefile's --defsym) */
#define line forth_accept_line
#else
        static char line[TIBMAX]; /* the console's line editor (resident) */
#endif
        int k = con_readline(line, (uint16_t)(max + 1 < TIBMAX ? max + 1 : TIBMAX));
        for (c = 0; k > 0 && c < (uint8_t)k; c++)
            d_poke(a + n++, (uint8_t)line[c]);
    }
#endif
    return n;
}

// M*/ ( d1 n1 +n2 -- d2 ): d1 * n1 / n2, with a 48-bit product so it
// doesn't overflow. By hand, a 16-bit word at a time: C's 32-bit
// division would link a library routine of about 340 resident bytes.
// The quotient rounds toward zero (symmetric, like SM/REM). (// as the
// word's name would end a /* comment.)
static uint16_t div32_16(uint32_t n, uint16_t d, uint16_t *r) /* n < d << 16 */
{
    uint16_t q = 0;
    uint8_t k;
    for (k = 16; k; k--) {
        uint8_t top = (uint8_t)(n >> 31);
        n <<= 1;
        q <<= 1;
        if (top || (uint16_t)(n >> 16) >= d) {
            n -= (uint32_t)d << 16;
            q |= 1;
        }
    }
    *r = (uint16_t)(n >> 16);
    return q;
}

static void mstarslash(void)
{
    uint16_t n2 = pop(), n1 = pop(), w[3], r = 0;
    uint32_t u = pop_ud(), p; /* d1's magnitude, unsigned: -MIN-2INT fits */
    uint8_t neg = 0, k;
    if (!n2)
        f_abort(ERR_DIV0);
    if (u & 0x80000000) {
        neg = 1;
        u = -u;
    }
    if ((int16_t)n1 < 0) {
        neg ^= 1;
        n1 = (uint16_t)-(int16_t)n1;
    }
    if ((int16_t)n2 < 0) /* +n2 should be positive; take it as it comes */
        f_abort(ERR_RANGE);
    p = (u & 0xFFFF) * n1; /* the 48-bit product, as three 16-bit words */
    w[2] = (uint16_t)p;
    p = (p >> 16) + (u >> 16) * n1;
    w[1] = (uint16_t)p;
    w[0] = (uint16_t)(p >> 16);
    for (k = 0; k < 3; k++) /* divided, the high word first */
        w[k] = div32_16((uint32_t)r << 16 | w[k], n2, &r);
    u = (uint32_t)w[1] << 16 | w[2];
    /* a signed double holds up to 2^31 - 1, or 2^31 when negative */
    if (w[0] || u > (neg ? 0x80000000u : 0x7FFFFFFFu))
        f_abort(ERR_RANGE);
    push_ud(neg ? -u : u);
}

BANKED_ENTRY void sys_dispatch3(uint8_t id)
{
    uint16_t v;
    switch (id) {
    case S_DOT:
        show_n((int16_t)pop(), 0, 1);
        break;
    case S_UDOT:
        show(pop(), 0, 0, 1);
        break;
    case S_DDOT:
        show_n((int32_t)pop_ud(), 0, 1);
        break;
    case S_DOTR:
    case S_UDOTR:
        v = pop(); /* the width */
        if (id == S_DOTR)
            show_n((int16_t)pop(), (uint8_t)v, 0);
        else
            show(pop(), 0, (uint8_t)v, 0);
        break;
    case S_DOTS: { /* <depth> then the cells, deepest first */
        uint8_t x;
        emit('<');
        show((DSP0 - f_dsp) / 2, 0, 0, 0);
        emit('>');
        emit(' ');
        for (x = DSP0 - 2; x >= f_dsp && x < DSP0; x -= 2)
            show_n((int16_t)DS_CELL(x), 0, 1);
        break;
    }
    case S_ABORTQ_RT: { /* ( flag addr u ): a true flag stops, with the message */
        uint16_t u = pop(), a = pop();
        if (pop()) {
            abortq_a = a;
            abortq_n = u;
            f_abort(ERR_ABORTQ);
        }
        break;
    }
    case S_DEFERSTORE:
        v = pop();
        defer_store(v, pop());
        break;
    case S_DEFERFETCH: { /* ( xt1 -- xt2 ) */
        uint8_t b;
        v = pop();
        b = DICT0 + (uint8_t)(v >> 13);
        v = (v & 0x1FFF) | 0xA000;
        push(cb_peek(b, v + 7) | (uint16_t)cb_peek(b, v + 8) << 8);
        break;
    }
    case S_COUNT: /* ( c-addr -- addr u ) */
        v = pop();
        push(v + 1);
        push(d_peek(v));
        break;
    case S_QUIT: /* back to the prompt; the data stack stays */
        f_abort(ERR_QUIT);
    case S_2FETCH: /* ( addr -- x1 x2 ): x2 at addr, x1 after it */
        v = pop();
        push(d_peek16(v + 2));
        push(d_peek16(v));
        break;
    case S_2STORE: { /* ( x1 x2 addr -- ) */
        uint16_t x2;
        v = pop();
        x2 = pop();
        d_poke16(v, x2);
        d_poke16(v + 2, pop());
        break;
    }
    case S_FILL:  /* ( addr u c -- ) */
    case S_ERASE: { /* ( addr u -- ) */
        uint8_t c = id == S_FILL ? (uint8_t)pop() : 0;
        uint16_t u = pop();
        v = pop();
        while (u--)
            d_poke(v++, c);
        break;
    }
    case S_MOVE: { /* ( a b u -- ) */
        uint16_t u = pop(), b = pop();
        move(pop(), b, u);
        break;
    }
    case S_SOURCE: /* in EVALUATE, the string itself (tib holds a copy) */
        push(src_id == 0xFFFF ? src_addr : (uint16_t)(uintptr_t)tib);
        push(tlen);
        break;
    case S_WORD:
        push(word((uint8_t)pop()));
        break;
    case S_FIND:
        find_counted(pop());
        break;
    case S_TONUMBER:
        to_number();
        break;
    case S_KEY: { /* wait for a key */
        uint8_t c;
        while (!(c = cbm_k_getin())) {
            if (forth_stopped()) {
                forth_stop_clear();
                f_abort(ERR_STOP);
            }
            if (forth_trail_any)
                forth_trails(); /* the moving turtles' trails while it waits */
        }
        push(c);
        break;
    }
    case S_ACCEPT: {
        uint16_t n = pop();
        push(accept(pop(), n));
        break;
    }
    case S_ENVQ: /* ( addr u -- false ): no environment queries answered */
        pop();
        pop();
        push(0);
        break;
    case S_PICK:   /* ( xu .. x0 u -- xu .. x0 xu ) */
    case S_ROLL: { /* ( xu xu-1 .. x0 u -- xu-1 .. x0 xu ) */
        uint8_t u = (uint8_t)pop(), at;
        /* c[0] is x0. volatile: the compiler would make ROLL's loop a
           call to memmove, 149 resident bytes */
        volatile uint16_t *c = &DS_CELL(f_dsp);
        at = f_dsp + 2 * u;
        if (at >= DSP0 || at < f_dsp) /* not that deep */
            f_abort(ERR_DSUNDER);
        v = c[u];
        if (id == S_PICK) {
            push(v);
        } else {
            for (; u; u--)
                c[u] = c[u - 1];
            c[0] = v;
        }
        break;
    }
    case S_PAD: /* fixed, at the top of data space: the user's alone */
        push(PAD_ADDR);
        break;
    case S_UNUSED: /* in the place in use */
        push(DP_TOP - dp);
        break;
    case S_PARSE:      /* ( char -- addr u ) */
    case S_PARSENAME: { /* ( -- addr u ) */
        uint8_t start, n;
        if (id == S_PARSE)
            n = scan((uint8_t)pop(), 0, &start);
        else
            n = scan(' ', 1, &start);
        push((src_id == 0xFFFF ? src_addr : (uint16_t)(uintptr_t)tib) + start);
        push(n);
        break;
    }
    case S_SOURCEID:
        push(src_id);
        break;
    case S_REFILL:
        push(refill() ? 0xFFFF : 0);
        break;
    case S_SAVEINPUT: /* ( -- >in source-id 2 ), in a file ( -- pos >in source-id 4 ) */
        if (src_id && src_id != 0xFFFF)
            push_ud(line_pos); /* where this line starts in the file */
        push(tin);
        push(src_id);
        push(src_id && src_id != 0xFFFF ? 4 : 2);
        break;
    case S_RESTOREINPUT: { /* ( >in source-id 2 -- flag ): 0 if done */
        uint16_t n = pop(), id2, t;
        if (n == 4) { /* a line of a file: read it again */
            id2 = pop();
            t = pop();
            if (id2 != src_id || b5_file_restore(pop_ud())) {
                push(0xFFFF);
                break;
            }
            tin = t;
            push(0);
            break;
        }
        if (n != 2) { /* not ours: drop what was given */
            while (n--)
                pop();
            push(0xFFFF);
            break;
        }
        id2 = pop();
        t = pop();
        if (id2 == src_id) {
            tin = t;
            push(0);
        } else {
            push(0xFFFF);
        }
        break;
    }
    case S_MARKER_RT: { /* ( a ): what MARKER kept at a, put back */
        v = pop();
        nwords = d_peek16(v);
        b18_hash_trim(); /* the words gone from the names' hash too (hdr18.c) */
        nnames = d_peek16(v + 2);
        cp = d_peek16(v + 4);
        cp_idx = d_peek(v + 6);
        dp_other = d_peek16(v + 7); /* the other place, and which was in use */
        dp_fast = d_peek(v + 9);
        b_far_back(d_peek(v + 12), d_peek16(v + 10)); /* far memory's banks since */
        dp = v; /* the kept cells go too */
        cr_word = NO_WORD;
        while (since(sub_head)) /* REPLACES's names made since (sys4.c) */
            sub_head = d_peek16(sub_head);
        while (since(inc_head)) /* and INCLUDED's (sys5.c) */
            inc_head = d_peek16(inc_head);
        break;
    }
    case S_DDOTR: /* ( d n -- ) */
        v = pop();
        show_n((int32_t)pop_ud(), (uint8_t)v, 0);
        break;
    case S_MSTARSLASH:
        mstarslash();
        break;
    case S_KEYQ: /* a key waiting? (KEY then takes it) */
        push(cx16_k_kbdbuf_peek(0) >= 0 ? 0xFFFF : 0);
        break;
    case S_TIMEDATE: { /* ( -- sec min hour day month year ): the clock */
        cx16_date_time_t t;
        cx16_k_clock_get_date_time(&t);
        push(t.sec);
        push(t.min);
        push(t.hour);
        push(t.day);
        push(t.mon);
        push(1900 + t.year);
        break;
    }
    case S_LTNUM:
        hld = HOLD_MAX;
        break;
    case S_NUM:
        push_ud(digit(pop_ud()));
        break;
    case S_NUMS: {
        uint32_t u = pop_ud();
        do
            u = digit(u);
        while (u);
        push_ud(0);
        break;
    }
    case S_NUMGT:
        pop_ud();
        push((uint16_t)(HOLD_ADDR + hld));
        push(HOLD_MAX - hld);
        break;
    case S_HOLD:
        hold((char)pop());
        break;
    case S_HOLDS: { /* ( addr u ): the string goes in whole, last char first */
        uint16_t u = pop(), a = pop();
        while (u)
            hold((char)d_peek(a + --u));
        break;
    }
    case S_SIGN:
        if ((int16_t)pop() < 0)
            hold('-');
        break;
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
    case S_ALLOT: /* a negative n gives space back */
        v = pop();
        if ((int16_t)v >= 0)
            data_take(v);
        else if (dp - DP_START < (uint16_t)-(int16_t)v)
            f_abort(ERR_DATAUNDER); /* more than was ever taken */
        else
            dp += v;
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
    case S_IMMEDIATE:
        hdr_flags(nwords - 1, F_IMM, 0);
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
    case S_DOES_RT:
        do_does(pop());
        break;
    case S_THROW: { /* -1 is ABORT; anything else but 0 is caught as itself */
        uint8_t e;
        v = pop();
        if (v == 0xFFFF)
            f_abort(ERR_ABORT);
        if (!v)
            break;
        /* -2 is ABORT": the last one's message again (Forth 2012:
           "the ABORT" that generated the THROW"), so CATCH and THROW can
           pass an ABORT" on, as HELP does; without one, as other codes */
        if (v == 0xFFFE && abortq_n)
            f_abort(ERR_ABORTQ);
        /* one of Forth 2012's codes that has an error of ours: that
           error, for its message (CATCH still gives the same code) */
        for (e = 1; e <= ERR_LAST; e++)
            if (e != ERR_THROW && e != ERR_NOINCLUDE && e != ERR_UNDEF && e != ERR_CONLY &&
                e != ERR_NOTVALUE && e != ERR_NOTDEFER && e != ERR_ABORTQ &&
                (int16_t)v == err_std[e - 1])
                f_abort(e);
        f_throw = v;
        f_abort(ERR_THROW);
    }
    case S_TOBODY:
        push(to_body(pop()));
        break;
    case S_DEPTH:
        push((DSP0 - f_dsp) / 2);
        break;
    case S_ABORT:
        f_abort(ERR_ABORT);
    }
}
