/* word.h — strings, interned words, and variable/procedure bindings. */
#ifndef WORD_H
#define WORD_H

#include "core/obj.h"

#define WORD_MAX 255
#define OBHASH 128   /* buckets in the word table */

/* strings: chains of T_STR nodes, 4 chars each */
obj     str_new(const char *s, uint16_t len);   /* len < 1024 */
uint8_t str_copy(obj s, char *buf);   /* buf must hold WORD_MAX bytes */
bool str_eq(obj s, const char *buf, uint8_t len, bool low);   /* heap.c */

/* words */
void    words_init(void);
obj     intern(const char *s, uint8_t len);
obj     intern_cstr(const char *s);
uint8_t word_text(obj w, char *buf);
obj     word_canon(obj w);
obj     word_bind(obj w);          /* binding node, created if needed; NIL if
                                      the word can't name a variable */
obj     word_find_bind(obj w);     /* NIL if none                     */
obj     word_proc(obj w);          /* procref or NIL                  */
obj     word_from_text(const char *s, uint8_t len);   /* number if numeric */
obj     word_bucket(uint8_t i);    /* list of the words in table bucket i */

/* well-known words */
extern obj w_true, w_false, w_lparen, w_rparen, w_to, w_macro, w_end, w_uminus;
extern obj w_plus, w_minus, w_star, w_slash, w_eq, w_lt, w_gt, w_le, w_ge, w_ne;

static inline bool is_infix_char(char c)
{
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '=' || c == '<' ||
           c == '>';
}

#endif
