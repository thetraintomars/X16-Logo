/*
 * reader.c — the Logo reader.
 *
 * Words are separated by spaces and by [ ] { } ( ). {a b c} is an array
 * (origin 1, or {a b c}@0 for origin 0). Infix characters are NOT
 * separators here: [a+b] is a one-word list, as in UCBLogo. runparse()
 * does the extra splitting when a list is about to be run.
 *
 * ; starts a comment to end of line. \ makes the next character literal.
 *
 * Runs from code bank BANK_FRONT (called only by the REPL and parser).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank1.text" rodata = ".bank1.rodata"
#endif

#include "core/reader.h"
#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/stack.h"
#include "core/word.h"

static const char *rp, *rend;
static char wbuf[WORD_MAX + 1];

static inline bool is_space(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
static inline bool is_delim(char c)
{
    return is_space(c) || c == '[' || c == ']' || c == '{' || c == '}' || c == '(' ||
           c == ')' || c == ';';
}

static uint8_t read_word(void);
/* Reads a whole line into a list. Not recursive (the 6502's hardware
   stack is small): for each open bracket the list built so far waits on
   the evaluator stack as [head][tail][close], where close is the bracket
   that ends it (']' or '}', 0 at top level). */
static obj read_list(void)
{
    lbuild lb;   /* the innermost open list */
    lb_init(&lb);
    char close = 0;
    obj item = NIL;
    PROTECT(lb.head);
    PROTECT(item);
    while (rp < rend) {
        char ch = *rp;
        if (is_space(ch)) {
            ++rp;
        } else if (ch == ';') {
            while (rp < rend && *rp != '\n')
                ++rp;
        } else if (ch == '[' || ch == '{') {
            ++rp;
            spush(lb.head);
            spush(lb.tail);
            spush(mkfix(close));
            lb_init(&lb);
            close = ch == '[' ? ']' : '}';
        } else if (ch == ']' || ch == '}') {
            ++rp;
            if (ch != close)
                err_simple(ch == ']' ? "unexpected ']'" : "unexpected '}'");
            item = lb.head;   /* the finished list; back to its parent */
            close = (char)fixval(spop());
            lb.tail = spop();
            lb.head = spop();
            if (ch == '}') {
                int16_t origin = 1;
                if (rp < rend && *rp == '@') {   /* {a b}@0 */
                    ++rp;
                    num n;
                    int32_t v;
                    uint8_t len = read_word();
                    if (!num_parse(wbuf, len, &n) || !num_to_int(&n, &v) || v < FIX_MIN ||
                        v > FIX_MAX)
                        err_simple("bad array origin");
                    origin = (int16_t)v;
                }
                item = list_to_array(item, origin);
            }
            lb_add(&lb, item);
        } else if (ch == '(' || ch == ')') {
            ++rp;
            lb_add(&lb, ch == '(' ? w_lparen : w_rparen);
        } else {
            uint8_t n = read_word();
            lb_add(&lb, word_from_text(wbuf, n));
        }
    }
    UNPROTECT(2);
    return lb.head;
}

/* Reads the characters of one word into wbuf; returns its length. */
static uint8_t read_word(void)
{
    uint8_t n = 0;
    while (rp < rend && !is_delim(*rp)) {
        char ch = *rp++;
        if (ch == '\\' && rp < rend)
            ch = *rp++;
        if (n < WORD_MAX)
            wbuf[n++] = ch;
    }
    return n;
}

BANKED_ENTRY int8_t reader_parse_impl(const char *s, uint16_t len, obj *out)
{
    /* bracket balance first, so incomplete input needs no allocation */
    int16_t depth = 0;
    for (uint16_t i = 0; i < len; ++i) {
        char c = s[i];
        if (c == ';') {
            while (i < len && s[i] != '\n')
                ++i;
        } else if (c == '\\') {
            ++i;
        } else if (c == '[' || c == '{') {
            ++depth;
        } else if (c == ']' || c == '}') {
            if (--depth < 0)
                err_simple(c == ']' ? "unexpected ']'" : "unexpected '}'");
        }
    }
    if (depth > 0)
        return 1;
    rp = s;
    rend = s + len;
    *out = read_list();
    return 0;
}

/* ---- runparse -------------------------------------------------------- */

static char tbuf[WORD_MAX + 1];

static void add_piece(lbuild *lb, uint8_t start, uint8_t end)
{
    if (end > start)
        lb_add(lb, word_from_text(tbuf + start, (uint8_t)(end - start)));
}

static obj op_word(char c, char next, uint8_t *used)
{
    *used = 1;
    if (c == '<' && next == '=') { *used = 2; return w_le; }
    if (c == '<' && next == '>') { *used = 2; return w_ne; }
    if (c == '>' && next == '=') { *used = 2; return w_ge; }
    switch (c) {
    case '+': return w_plus;
    case '-': return w_minus;
    case '*': return w_star;
    case '/': return w_slash;
    case '=': return w_eq;
    case '<': return w_lt;
    default:  return w_gt;
    }
}

obj runparse(obj list)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    PROTECT(list);
    for (obj l = list; l != NIL; l = cdr(l)) {
        obj x = car(l);
        if (!is_word(x) || (node_extra(x) & WF_QUOTE) || x == w_lparen || x == w_rparen) {
            lb_add(&lb, x);
            continue;
        }
        uint8_t len = word_text(x, tbuf);
        bool has_op = false;
        for (uint8_t i = 0; i < len; ++i)
            if (is_infix_char(tbuf[i])) {
                has_op = true;
                break;
            }
        /* a lone operator word is already the interned operator, and a
           number like 1.5e-7 must not be split at its minus sign */
        num nv;
        if (!has_op || (len == 1) || num_parse(tbuf, len, &nv) ||
            (len == 2 && (x == w_le || x == w_ge || x == w_ne))) {
            lb_add(&lb, x);
            continue;
        }
        uint8_t start = 0, i = 0;
        if (tbuf[0] == '-' && !is_infix_char(tbuf[1])) {
            /* "-:x" or "-foo": unary minus (the reader already turned
               "-4" into a number) */
            lb_add(&lb, w_uminus);
            start = i = 1;
        }
        while (i < len) {
            if (is_infix_char(tbuf[i])) {
                add_piece(&lb, start, i);
                uint8_t used;
                obj op = op_word(tbuf[i], i + 1 < len ? tbuf[i + 1] : 0, &used);
                lb_add(&lb, op);
                i = (uint8_t)(i + used);
                start = i;
            } else {
                ++i;
            }
        }
        add_piece(&lb, start, len);
    }
    UNPROTECT(2);
    return lb.head;
}
