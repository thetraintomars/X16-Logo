/* words.c — more word and list primitives (Step 5a): membership,
   ordering, characters, case, REVERSE, GENSYM, QUOTED, FIRSTS.
   Runs from code bank BANK_PRIMS. Letters compare without regard to
   case unless CASEIGNOREDP is FALSE (logic.c case_fold), as in UCBLogo. */
#if defined(HAL_X16)
#pragma clang section text = ".bank3.text" rodata = ".bank3.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/word.h"
#include "prims/prims.h"

#define NOT_FOUND 0xFFFF

static inline char lower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }
static inline char upper(char c) { return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }
static bool fold;   /* case_fold(), looked up once per call */
static char cmp(char c) { return fold ? lower(c) : c; }

/* ---- membership ------------------------------------------------------ */

static uint8_t member_len;   /* length of the word searched (in txt_a) */

/* Looks for pargs[0] in pargs[1].
   List: *tail = the part starting at the first member EQUALP to it
   (NIL if none); returns 0 or NOT_FOUND.
   Word: only a one-character word can be a member; returns the index of
   the first matching character in txt_a, or NOT_FOUND. */
static uint16_t member_find(obj *tail)
{
    obj thing = pargs[0], l = pargs[1];
    if (is_array(l)) {   /* MEMBERP only: MEMBER rejects arrays (UCBLogo) */
        for (uint16_t i = 0, n = array_len(l); i < n; ++i)
            if (logo_equal(array_item(l, i), thing))
                return 0;
        return NOT_FOUND;
    }
    if (is_list(l)) {
        while (l != NIL && !logo_equal(car(l), thing))
            l = cdr(l);
        *tail = l;
        return l == NIL ? NOT_FOUND : 0;
    }
    member_len = arg_text(1, txt_a);
    if (!is_wordlike(thing) || obj_text(thing, txt_b) != 1)
        return NOT_FOUND;
    fold = case_fold();
    char c = cmp(txt_b[0]);
    for (uint8_t i = 0; i < member_len; ++i)
        if (cmp(txt_a[i]) == c)
            return i;
    return NOT_FOUND;
}

obj p_memberp(void)
{
    obj tail;
    return truth_obj(member_find(&tail) != NOT_FOUND);
}

obj p_member(void)
{
    if (is_array(pargs[1]))
        err_bad_input(pargs[1]);
    obj tail = NIL;
    uint16_t i = member_find(&tail);
    if (is_list(pargs[1]))
        return tail;
    if (i == NOT_FOUND)
        i = member_len;   /* empty word */
    return word_from_text(txt_a + i, (uint8_t)(member_len - i));
}

obj p_substringp(void)
{
    if (!is_wordlike(pargs[0]) || !is_wordlike(pargs[1]))
        return w_false;
    uint8_t n = obj_text(pargs[0], txt_a);
    uint8_t m = obj_text(pargs[1], txt_b);
    fold = case_fold();
    /* try each start position in the second word */
    for (uint16_t s = 0; s + n <= m; ++s) {
        uint8_t k = 0;
        while (k < n && cmp(txt_a[k]) == cmp(txt_b[s + k]))
            ++k;
        if (k == n)
            return w_true;
    }
    return w_false;
}

obj p_beforep(void)
{
    uint8_t n = arg_text(0, txt_a);
    uint8_t m = arg_text(1, txt_b);
    fold = case_fold();
    for (uint8_t k = 0; k < n && k < m; ++k) {
        char a = cmp(txt_a[k]), b = cmp(txt_b[k]);
        if (a != b)
            return truth_obj(a < b);
    }
    return truth_obj(n < m);   /* a proper prefix comes first */
}

/* ---- characters ------------------------------------------------------ */

obj p_ascii(void)
{
    if (arg_text(0, txt_a) != 1)
        err_bad_input(pargs[0]);
    return mkfix((uint8_t)txt_a[0]);
}

/* VBARREDP char: no character keeps a mark of having been typed in bars
   or after a backslash here (the reader takes them as ordinary ones), so
   always FALSE; one character, as ASCII wants */
obj p_vbarredp(void)
{
    p_ascii();
    return w_false;
}

obj p_char(void)
{
    int32_t c = arg_int(0);
    if (c < 0 || c > 255)
        err_bad_input(pargs[0]);
    txt_a[0] = (char)c;
    return word_from_text(txt_a, 1);
}

/* HEX n / (HEX n width), BIN n / (BIN n width): n written with the
   X16's $ (hex) or % (binary) mark, the forms the reader takes back as
   numbers (Tim, 2026-12-27). A negative n shows as its 32 bits, so HEX -1
   is $FFFFFFFF; the width pads with zeros up to 8 hex or 32 binary digits,
   more digits than that would be more than 32 bits. */
static obj in_base(uint8_t shift, char mark, uint8_t most)
{
    uint32_t u = (uint32_t)arg_int(0);
    uint8_t width = 1;
    if (pargc > 1) {
        int32_t w = arg_int(1);
        if (w < 1 || w > most)
            err_bad_input(pargs[1]);
        width = (uint8_t)w;
    }
    uint8_t at = 33, mask = (uint8_t)((1u << shift) - 1);
    do {
        uint8_t d = (uint8_t)u & mask;
        txt_a[at--] = (char)(d < 10 ? '0' + d : 'A' - 10 + d);
        u >>= shift;
    } while (u || 33 - at < width);
    txt_a[at] = mark;
    return word_from_text(txt_a + at, (uint8_t)(34 - at));
}

obj p_hex(void) { return in_base(4, '$', 8); }
obj p_bin(void) { return in_base(1, '%', 32); }

static obj recase(bool up)
{
    uint8_t n = arg_text(0, txt_a);
    for (uint8_t i = 0; i < n; ++i)
        txt_a[i] = up ? upper(txt_a[i]) : lower(txt_a[i]);
    return word_from_text(txt_a, n);
}

obj p_uppercase(void) { return recase(true); }
obj p_lowercase(void) { return recase(false); }

/* ---- building -------------------------------------------------------- */

obj p_reverse(void)
{
    obj x = pargs[0];
    if (is_list(x)) {
        obj r = NIL;
        PROTECT(r);
        for (; x != NIL; x = cdr(x))
            r = cons(car(x), r);
        UNPROTECT(1);
        return r;
    }
    uint8_t n = arg_text(0, txt_a);
    for (uint8_t i = 0, j = (uint8_t)(n - 1); n && i < j; ++i, --j) {
        char t = txt_a[i];
        txt_a[i] = txt_a[j];
        txt_a[j] = t;
    }
    return word_from_text(txt_a, n);
}

/* G1, G2, ... as in UCBLogo (lower case: g1). */
obj p_gensym(void)
{
    static uint16_t gensym_n;
    uint16_t v = ++gensym_n;
    char *p = txt_a + 8;   /* digits written backwards from here */
    do {
        *--p = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    *--p = 'g';
    return word_from_text(p, (uint8_t)(txt_a + 8 - p));
}

/* A list as it is; a word with a quote in front ("abc -> "abc). */
obj p_quoted(void)
{
    if (is_list(pargs[0]))
        return pargs[0];
    uint8_t n = arg_text(0, txt_b);
    if (n == WORD_MAX)
        err_simple(7, BSTR("Word too long"));
    txt_a[0] = '"';
    for (uint8_t i = 0; i < n; ++i)
        txt_a[i + 1] = txt_b[i];
    return word_from_text(txt_a, (uint8_t)(n + 1));
}

/* FIRSTS / BUTFIRSTS: FIRST or BUTFIRST of every member of a list. */
static obj map_list(obj (*f)(obj))
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (obj l = arg_list(0); l != NIL; l = cdr(l))
        lb_add(&lb, f(car(l)));
    UNPROTECT(1);
    return lb.head;
}

obj p_firsts(void) { return map_list(first_of); }
obj p_butfirsts(void) { return map_list(butfirst_of); }
