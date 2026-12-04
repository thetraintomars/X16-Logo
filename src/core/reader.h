/* reader.h — text to Logo lists. */
#ifndef READER_H
#define READER_H

#include "core/obj.h"

/* Parse text into a list of words, numbers and sublists.
   Returns 0 when complete (*out set), or 1 if a [ is still open and the
   caller should append another line and try again. */
int8_t reader_parse(const char *s, uint16_t len, obj *out);

/* Split words at infix operators, as needed before running a list:
   [print 3+4] -> [print 3 + 4]. Quoted words are left alone. */
obj runparse(obj list);

#endif
