/* reader.h — text to Logo lists. */
#ifndef READER_H
#define READER_H

#include "core/obj.h"

/* Parse one line of text into a list of words, numbers and sublists.
   more: this line continues the instruction of the previous call.
   Returns 0 when the instruction is complete; 1 if a [ or { is still
   open, 2 if only a ( is: then the caller passes the next line with
   more = true (an instruction can span any number of lines). *out is
   the instruction so far in every case. */
int8_t reader_parse(const char *s, uint16_t len, bool more, obj *out);

/* the unfinished instruction between lines (a GC root, eval.c) */
extern obj rd_head;

/* Split words at infix operators, as needed before running a list:
   [print 3+4] -> [print 3 + 4]. Quoted words are left alone. */
obj runparse(obj list);

#endif
