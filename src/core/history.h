/* history.h — command-line history (history.c). */
#ifndef HISTORY_H
#define HISTORY_H

#include "core/obj.h"

#define HISTORY_MAX 20   /* lines kept */

extern obj history;      /* newest first: T_STR chains (a GC root) */

/* remember the line s[0..n) (repl.c, bank 7) */
void history_add(const char *s, uint16_t n);

#endif
