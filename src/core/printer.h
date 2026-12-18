/* printer.h — turning Logo values into text. */
#ifndef PRINTER_H
#define PRINTER_H

#include "core/obj.h"

typedef void (*putc_fn)(char c);

/* how: PR_BRACKETS puts [ ] around a top-level list (SHOW; PRINT has
   none), PR_LIMITS applies PRINTDEPTHLIMIT PRINTWIDTHLIMIT FULLPRINTP
   (PRINT SHOW TYPE), PR_FULL puts bars around words that need them (PO);
   true and false still mean brackets or not */
#define PR_BRACKETS 1
#define PR_LIMITS   2
#define PR_FULL     4
void    print_obj(obj o, uint8_t how, putc_fn put);
uint8_t obj_text(obj o, char *buf);   /* words and numbers; buf >= 256 */

#endif
