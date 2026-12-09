/* parse.h — turning token lists into call trees, and procedure storage. */
#ifndef PARSE_H
#define PARSE_H

#include "core/obj.h"

extern uint16_t defgen;   /* bumped whenever a procedure is (re)defined */

/* runparse + treeify a list: returns a list of instruction trees */
obj treeify_list(obj list);

/* Procedure definition and its compiled form */
void proc_define(obj name, obj formals, obj lines);
obj  proc_cache(obj proc);   /* (binds . trees), rebuilt when defgen changes */

/* "I don't know how to X": load LOGOLIB/X.LG if there is one; outputs
   X's procedure or NIL (repl.c, through far.c) */
obj proc_autoload(obj word);

/* arity of a procref (primitive fixnum or T_PROC) */
void procref_arity(obj p, uint8_t *dflt, uint8_t *min, uint8_t *max);

#endif
