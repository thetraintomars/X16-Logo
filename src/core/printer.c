/* printer.c — PRINT / SHOW formatting. */
#include <string.h>

#include "core/printer.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/word.h"

static char pbuf[WORD_MAX + 1];

uint8_t obj_text(obj o, char *buf)
{
    num n;
    if (num_is_number_obj(o) && num_of(o, &n))
        return num_format(&n, buf);
    if (is_word(o))
        return word_text(o, buf);
    const char *s = o == UNBOUND ? "<unbound>"
                  : o == NOVALUE ? "<novalue>"
                  : is_tag(o, T_PROC) ? "<procedure>"
                  : "<internal>";
    uint8_t len = (uint8_t)strlen(s);
    memcpy(buf, s, len + 1);
    return len;
}

static void print_rec(obj o, bool brackets, putc_fn put, uint8_t depth)
{
    if (is_list(o)) {
        if (depth > 20) {
            put('.');
            put('.');
            put('.');
            return;
        }
        if (brackets)
            put('[');
        for (bool first = true; o != NIL; o = cdr(o), first = false) {
            if (!first)
                put(' ');
            print_rec(car(o), true, put, (uint8_t)(depth + 1));
        }
        if (brackets)
            put(']');
        return;
    }
    if (is_array(o)) {
        if (depth > 20) {
            put('.');
            put('.');
            put('.');
            return;
        }
        put('{');
        for (uint16_t i = 0, n = (uint16_t)fixval(node_a(o)); i < n; ++i) {
            if (i)
                put(' ');
            print_rec(array_item(o, i), true, put, (uint8_t)(depth + 1));
        }
        put('}');
        if (node_b(o) != mkfix(1)) {
            put('@');
            print_rec(node_b(o), true, put, depth);
        }
        return;
    }
    uint8_t n = obj_text(o, pbuf);
    for (uint8_t i = 0; i < n; ++i)
        put(pbuf[i]);
}

void print_obj(obj o, bool brackets, putc_fn put) { print_rec(o, brackets, put, 0); }
