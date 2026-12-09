/* printer.c — text of words and numbers (resident). PRINT / SHOW
   formatting of lists and arrays is in print.c (code bank 6), reached
   through print_obj in far.c. */
#include <string.h>

#include "core/printer.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/word.h"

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
