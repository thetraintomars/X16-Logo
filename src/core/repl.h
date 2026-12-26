/* repl.h — the read-eval-print loop and interpreter startup. */
#ifndef REPL_H
#define REPL_H

#include <stdbool.h>
#include <stdint.h>

enum { LOGO_INIT_OK = 0, LOGO_INIT_NO_MEMORY, LOGO_INIT_NO_CODE };

int8_t logo_init(void);   /* LOGO_INIT_OK or the reason it failed */
void   repl_run(void);    /* returns at end of input or after BYE  */
void   repl_quit(void);
void   start_vars(void);  /* LOGOVERSION, LOGOPLATFORM, CASEIGNOREDP (startvars.c) */

extern bool logo_quit;

#endif
