/* printer.h — turning Logo values into text. */
#ifndef PRINTER_H
#define PRINTER_H

#include "core/obj.h"

typedef void (*putc_fn)(char c);

/* brackets: put [ ] around a top-level list (SHOW) or not (PRINT) */
void    print_obj(obj o, bool brackets, putc_fn put);
uint8_t obj_text(obj o, char *buf);   /* words and numbers; buf >= 256 */

#endif
