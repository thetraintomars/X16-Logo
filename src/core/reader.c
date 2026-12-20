/*
 * reader.c — the Logo reader.
 *
 * Words are separated by spaces and by [ ] { }, and at the top level of a
 * line by ( ) (inside a list they are characters until it is run, when
 * runparse splits them off). {a b c} is an array
 * (origin 1, or {a b c}@0 for origin 0). Infix characters are NOT
 * separators here: [a+b] is a one-word list, as in UCBLogo. runparse()
 * does the extra splitting when a list is about to be run.
 *
 * ; starts a comment to end of line. \ makes the next character literal,
 * and so does |...| for all the characters between the bars.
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

static bool rd_barred;   /* read_word: the word had |...| in it */
static const char *rp, *rend;
static char wbuf[WORD_MAX + 1];

static inline bool is_space(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
static inline bool is_delim(char c)
{
    return is_space(c) || c == '[' || c == ']' || c == '{' || c == '}' || c == '(' ||
           c == ')' || c == ';';
}

static uint8_t read_word(bool in_list);
/* The instruction being read can span several lines (while a bracket
   or parenthesis is open, or after a ~), so the reader carries on where
   the last line stopped: the innermost open list is kept here, and each
   enclosing one waits on the evaluator stack as [head][tail][close],
   where close is the bracket that ends it (']' or '}', 0 at top level).
   Between lines the REPL allocates (it keeps the source text of TO
   bodies, repl.c), so rd_head is a GC root (eval_gc_mark); rd_tail is
   in rd_head's list. Not recursive: the 6502's hardware stack is small. */
obj rd_head;                   /* the innermost open list */
static obj rd_tail;
static char rd_close;          /* its closing bracket, 0 at top level  */
static int8_t rd_parens;       /* ( not yet closed, outside brackets   */

static void read_line(void)
{
    lbuild lb = {rd_head, rd_tail};
    char close = rd_close;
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
                err_simple(ch == ']' ? 26 : 27, ch == ']' ? "unexpected ']'" : "unexpected '}'");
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
                    uint8_t len = read_word(false);
                    if (!num_parse(wbuf, len, &n) || !num_to_int(&n, &v) || v < FIX_MIN ||
                        v > FIX_MAX)
                        err_simple(7, BSTR("bad array origin"));
                    origin = (int16_t)v;
                }
                item = list_to_array(item, origin);
            }
            lb_add(&lb, item);
        } else if ((ch == '(' || ch == ')') && close == 0) {
            /* at the top level ( and ) are tokens; inside brackets they
               are ordinary characters until the list is run (runparse),
               as in UCBLogo: [(1-9)?] stays one word */
            ++rp;
            rd_parens = (int8_t)(rd_parens + (ch == '(' ? 1 : -1));
            lb_add(&lb, ch == '(' ? w_lparen : w_rparen);
        } else {
            uint8_t n = read_word(close != 0);
            obj w = word_from_text(wbuf, n);
            if (rd_barred && is_word(w) && w != w_lparen && w != w_rparen)
                node_set_extra(w, (uint8_t)(node_extra(w) | WF_BARRED));
            lb_add(&lb, w);
        }
    }
    rd_head = lb.head;
    rd_tail = lb.tail;
    rd_close = close;
    UNPROTECT(2);
}

/* Reads the characters of one word into wbuf; returns its length.
   rd_barred: it had |...| in it. */
static uint8_t read_word(bool in_list)
{
    uint8_t n = 0;
    bool bars = false;   /* inside |...|: spaces, brackets and ; are letters */
    rd_barred = false;
    /* in a list ( and ) are letters, except after a |...| part: there
       they end the word, so [(word "|x y|)] runs with its ) (the word is
       kept whole when run: WF_BARRED, runparse) */
    while (rp < rend && (bars || !is_delim(*rp) ||
                         (in_list && !rd_barred && (*rp == '(' || *rp == ')')))) {
        char ch = *rp++;
        if (ch == '|') {   /* UCBLogo: |...| quotes characters; bars dropped */
            bars = !bars;
            rd_barred = true;
            continue;
        }
        if (ch == '\\' && rp < rend)
            ch = *rp++;
        if (n < WORD_MAX)
            wbuf[n++] = ch;
    }
    return n;
}

BANKED_ENTRY int8_t reader_parse_impl(const char *s, uint16_t len, bool more, obj *out)
{
    if (!more) {
        rd_head = rd_tail = NIL;
        rd_close = 0;
        rd_parens = 0;
    }
    rp = s;
    rend = s + len;
    read_line();
    *out = rd_head;   /* also when unfinished: at the end of the input the
                         caller passes it on, and the parser then reports
                         the missing ) (before, *out was left as it was) */
    if (rd_close)
        return 1;
    if (rd_parens > 0)
        return 2;
    return 0;
}

/* ---- PARSE and RUNPARSE (from far.c: a primitive can't name bank 1,
   whose number in prims[] means bank 17) ---------------------------------
   PARSE "text: the list READLIST would give for that line. RUNPARSE: a
   list (or a word, PARSEd first) split at infix operators, as before
   running it: runparse "|print 3+4| -> [print 3 + 4]. */
#include "prims/prims.h"

static obj parse_text(void)
{
    obj out;
    reader_parse_impl(txt_a, arg_text(0, txt_a), false, &out);
    /* lists still open end with the text ("|[a b| -> [[a b]], as in
       UCBLogo): each parent waits on the stack (read_line) */
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    while (rd_close) {
        if (rd_close == '}')
            rd_head = list_to_array(rd_head, 1);
        rd_close = (char)fixval(spop());
        lb.tail = spop();
        lb.head = spop();
        lb_add(&lb, rd_head);   /* rd_head: a GC root meanwhile */
        rd_head = lb.head;
    }
    UNPROTECT(1);
    out = rd_head;
    rd_head = rd_tail = NIL;   /* not kept alive by the reader */
    rd_parens = 0;
    return out;
}

BANKED_ENTRY obj parse_impl(bool run)
{
    if (!run)
        return parse_text();
    return runparse(is_list(pargs[0]) ? pargs[0] : parse_text());
}

/* ---- runparse -------------------------------------------------------- */

/* runparse's word buffer is the reader's (wbuf), saving 256 bytes of
   low RAM: the two never overlap. runparse finishes a list before the
   parser looks anything up, and the reader runs again only from there
   (loading a library file), never from inside runparse or read_line. */
#define tbuf wbuf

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
        if (!is_word(x) || x == w_lparen || x == w_rparen ||
            (!IS_FIX(x) && (node_extra(x) & WF_BARRED))) {
            lb_add(&lb, x);
            continue;
        }
        uint8_t len = word_text(x, tbuf);
        if (node_extra(x) & WF_QUOTE) {
            /* a quoted word keeps its infix characters ("a+b) but ends at
               a parenthesis: [(list "x)] runs as ( list "x ) */
            uint8_t start = 0;
            for (uint8_t i = 0; i < len; ++i)
                if (tbuf[i] == '(' || tbuf[i] == ')') {
                    add_piece(&lb, start, i);
                    lb_add(&lb, tbuf[i] == '(' ? w_lparen : w_rparen);
                    start = (uint8_t)(i + 1);
                }
            if (start == 0)
                lb_add(&lb, x);
            else
                add_piece(&lb, start, len);
            continue;
        }
        bool has_op = false;
        for (uint8_t i = 0; i < len; ++i)
            if (is_infix_char(tbuf[i]) || tbuf[i] == '(' || tbuf[i] == ')') {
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
            if (tbuf[i] == '(' || tbuf[i] == ')') {   /* "(sum" from a list */
                add_piece(&lb, start, i);
                lb_add(&lb, tbuf[i] == '(' ? w_lparen : w_rparen);
                start = ++i;
            } else if (is_infix_char(tbuf[i])) {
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
