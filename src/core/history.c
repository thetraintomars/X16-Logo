/*
 * history.c — the lines typed at the prompt, for the line editors' Up
 * and Down keys (hal.h con_history, hal/con.c con_recall).
 *
 * The REPL adds each line it reads from the keyboard (repl.c
 * history_add, also the lines of a TO and continuation lines; not
 * READLIST's, nor files'), skipping empty lines and a repeat of the last
 * one. The newest HISTORY_MAX are kept, newest first, as T_STR chains
 * (word.c str_new: 4 characters a node, no low RAM). `history` is a GC
 * root (eval.c).
 *
 * Resident: the X16 and host line editors call con_history from
 * resident code or from any bank.
 */
#include "core/heap.h"
#include "core/history.h"
#include "core/word.h"
#include "hal/hal.h"

obj history;

/* line `back` lines ago (0: the last) into buf; its length, or -1 if
   there aren't that many. Copied with word.c's str_copy, so at most
   WORD_MAX (255) characters come back: the line editors' buffers are
   bigger (max is at least WORD_MAX + 1), and longer lines are rare. */
int con_history(uint8_t back, char *buf, uint16_t max)
{
    (void)max;
    obj l = history;
    for (; back > 0 && l != NIL; --back)
        l = cdr(l);
    if (l == NIL)
        return -1;
    return str_copy(car(l), buf);
}
