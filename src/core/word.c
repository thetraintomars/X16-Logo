/*
 * word.c — strings and the word table (obarray).
 *
 * Every word is interned exactly as spelled, so "Hello and "hello are two
 * word objects. Each points (field b) to its lower-case canonical word,
 * which owns the binding: variable value, procedure, property list. That
 * makes names case-insensitive while printing keeps the user's spelling.
 *
 * Unreferenced words with no binding are removed from the table by the GC.
 */
#include <string.h>

#include "core/word.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"

static obj obarray[OBHASH];

obj word_bucket(uint8_t i) { return obarray[i]; }

obj w_true, w_false, w_lparen, w_rparen, w_to, w_macro, w_end, w_uminus;
obj w_plus, w_minus, w_star, w_slash, w_eq, w_lt, w_gt, w_le, w_ge, w_ne;

/* ---- strings --------------------------------------------------------- */

static inline char lower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }

/* low: the text as if in lower case (intern's canonical words, made
   without a copy of the text: intern is recursive, so a buffer there
   would be on the C stack at every level) */
static obj str_make(const char *s, uint16_t len, bool low)
{
    obj next = NIL;
    PROTECT(next);
    uint8_t nchunks = len ? (uint8_t)((len + 3) / 4) : 1;
    for (uint8_t i = nchunks; i-- > 0;) {
        uint16_t off = (uint16_t)(i * 4);
        uint8_t n = (uint8_t)(len - off > 4 ? 4 : len - off);
        obj h = node_new(T_STR, NIL, NIL, next);
        node_set_extra(h, n);
        for (uint8_t k = 0; k < n; ++k)
            node_set_byte(h, (uint8_t)(2 + k), (uint8_t)(low ? lower(s[off + k]) : s[off + k]));
        next = h;
    }
    UNPROTECT(1);
    return next;
}

obj str_new(const char *s, uint16_t len) { return str_make(s, len, false); }

uint8_t str_copy(obj s, char *buf)
{
    uint8_t len = 0;
    for (; s != NIL; s = node_c(s)) {
        uint8_t n = node_extra(s);
        for (uint8_t k = 0; k < n && len < WORD_MAX; ++k)
            buf[len++] = (char)node_byte(s, (uint8_t)(2 + k));
    }
    buf[len] = 0;
    return len;
}

static bool str_eq(obj s, const char *buf, uint8_t len, bool low)
{
    uint8_t pos = 0;
    for (; s != NIL; s = node_c(s)) {
        uint8_t n = node_extra(s);
        if (pos + n > len)
            return false;
        for (uint8_t k = 0; k < n; ++k)
            if ((char)node_byte(s, (uint8_t)(2 + k)) != (low ? lower(buf[pos + k]) : buf[pos + k]))
                return false;
        pos = (uint8_t)(pos + n);
    }
    return pos == len;
}

/* ---- interning ------------------------------------------------------- */

static uint8_t hash(const char *s, uint8_t len, bool low)
{
    uint8_t h = len;
    for (uint8_t i = 0; i < len; ++i)
        h = (uint8_t)(((h << 1) | (h >> 7)) ^ (uint8_t)(low ? lower(s[i]) : s[i]));
    return h & (OBHASH - 1);
}

/* the word spelled s, or with low, the word spelled s in lower case.
   No copy of the text in lower case: this is recursive (the word after
   a " or :, and the canonical word), so a buffer would be on the C
   stack at each level. */
static obj intern_low(const char *s, uint8_t len, bool low)
{
    uint8_t hv = hash(s, len, low);
    for (obj c = obarray[hv]; c != NIL; c = cdr(c)) {
        obj w = car(c);
        if (str_eq(node_a(w), s, len, low))
            return w;
    }

    obj aux = NIL, canon = NIL, w = NIL;
    PROTECT(aux);
    PROTECT(canon);
    PROTECT(w);

    uint8_t flags = 0;
    if ((len > 1 && (s[0] == '"' || s[0] == ':')) || (len == 1 && s[0] == '"')) {
        flags = s[0] == '"' ? WF_QUOTE : WF_COLON;
        aux = intern_low(s + 1, (uint8_t)(len - 1), low);
    }

    bool is_lower = true;
    for (uint8_t i = 0; !low && i < len; ++i)
        if (s[i] != lower(s[i])) {
            is_lower = false;
            break;
        }
    if (!is_lower)
        canon = intern_low(s, len, true);

    w = str_make(s, len, low);
    w = node_new(T_WORD, w, canon, aux);
    if (is_lower) {
        node_set_b(w, w);
        flags |= WF_CANON;
    }
    node_set_extra(w, flags);
    obarray[hv] = cons(w, obarray[hv]);
    UNPROTECT(3);
    return w;
}

obj intern(const char *s, uint8_t len) { return intern_low(s, len, false); }

obj intern_cstr(const char *s) { return intern(s, (uint8_t)strlen(s)); }

uint8_t word_text(obj w, char *buf) { return str_copy(node_a(w), buf); }

obj word_canon(obj w) { return node_b(w); }

obj word_find_bind(obj w)
{
    if (!is_word(w))
        return NIL;
    obj cw = word_canon(w);
    if (node_extra(cw) & (WF_QUOTE | WF_COLON))
        return NIL;
    return node_c(cw);
}

obj word_bind(obj w)
{
    if (!is_word(w))
        return NIL;
    obj cw = word_canon(w);
    if (node_extra(cw) & (WF_QUOTE | WF_COLON))
        return NIL;
    obj b = node_c(cw);
    if (b == NIL) {
        PROTECT(cw);
        b = node_new(T_BIND, UNBOUND, NIL, NIL);
        node_set_c(cw, b);
        UNPROTECT(1);
    }
    return b;
}

obj word_proc(obj w)
{
    obj b = word_find_bind(w);
    return b == NIL ? NIL : node_b(b);
}

obj word_from_text(const char *s, uint8_t len)
{
    num n;
    if (num_parse(s, len, &n)) {
        /* only treat it as a number if it prints back the same way,
           so words like 007 keep their spelling */
        char buf[24];
        uint8_t m = num_format(&n, buf);
        if (m == len && memcmp(buf, s, len) == 0)
            return num_make(&n);
    }
    return intern(s, len);
}

/* ---- setup ----------------------------------------------------------- */

static obj perm(const char *s)
{
    obj w = intern_cstr(s);
    node_set_extra(w, node_extra(w) | WF_PERM);
    return w;
}

void words_init(void)
{
    for (uint8_t i = 0; i < OBHASH; ++i)
        obarray[i] = NIL;
    w_true = perm("true");
    w_false = perm("false");
    w_lparen = perm("(");
    w_rparen = perm(")");
    w_to = perm("to");
    w_macro = perm(".macro");
    w_end = perm("end");
    w_plus = perm("+");
    w_minus = perm("-");
    w_star = perm("*");
    w_slash = perm("/");
    w_eq = perm("=");
    w_lt = perm("<");
    w_gt = perm(">");
    w_le = perm("<=");
    w_ge = perm(">=");
    w_ne = perm("<>");
    /* unary minus marker: a private word not in the table */
    obj name = str_new("-", 1);
    w_uminus = node_new(T_WORD, name, NIL, NIL);
    node_set_b(w_uminus, w_uminus);
    node_set_extra(w_uminus, WF_CANON | WF_PERM);
}

/* ---- GC hooks -------------------------------------------------------- */

static bool has_binding(obj w)
{
    if ((node_extra(w) & (WF_CANON | WF_QUOTE | WF_COLON)) != WF_CANON)
        return false;
    obj b = node_c(w);
    return b != NIL && (node_a(b) != UNBOUND || node_b(b) != NIL || node_c(b) != NIL);
}

void words_gc_mark(void)
{
    gc_mark(w_uminus);
    for (uint8_t i = 0; i < OBHASH; ++i)
        for (obj c = obarray[i]; c != NIL; c = cdr(c)) {
            gc_mark_node_only(c);
            obj w = car(c);
            if ((node_extra(w) & WF_PERM) || has_binding(w))
                gc_mark(w);
        }
}

void words_gc_prune(void)
{
    for (uint8_t i = 0; i < OBHASH; ++i) {
        obj prev = NIL, c = obarray[i];
        while (c != NIL) {
            obj next = cdr(c);
            obj w = car(c);
            bool keep = gc_is_marked(w);
            if (!keep && (node_extra(w) & (WF_CANON | WF_QUOTE | WF_COLON)) == WF_CANON) {
                /* keep a word whose binding is still referenced, e.g. a
                   saved LOCAL value or a compiled variable reference */
                obj b = node_c(w);
                if (b != NIL && gc_is_marked(b)) {
                    gc_mark(w);
                    keep = true;
                }
            }
            if (keep) {
                prev = c;
            } else {
                if (prev == NIL)
                    obarray[i] = next;
                else
                    node_set_b(prev, next);
                gc_unmark(c);
            }
            c = next;
        }
    }
}
