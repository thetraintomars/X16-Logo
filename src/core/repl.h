/* repl.h — the read-eval-print loop and interpreter startup. */
#ifndef REPL_H
#define REPL_H

#include <stdbool.h>

bool logo_init(void);   /* false if the machine lacks memory */
void repl_run(void);
void repl_quit(void);

#endif
