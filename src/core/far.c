/*
 * far.c — resident entry points into banked code (see bank.h).
 * Each wrapper maps in the callee's bank, calls it, and restores the
 * caller's bank. They must stay out of line so they remain resident.
 */
#include "core/bank.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/parse.h"
#include "core/repl.h"
#include "prims/prims.h"

obj  treeify_list_impl(obj list);
obj  proc_cache_impl(obj proc);
void repl_run_impl(void);

__attribute__((noinline)) obj treeify_list(obj list)
{
    PROF(treeify);
    return FAR(BANK_FRONT, treeify_list_impl(list));
}

__attribute__((noinline)) obj proc_cache(obj proc)
{
    return FAR(BANK_FRONT, proc_cache_impl(proc));
}

__attribute__((noinline)) void repl_run(void) { FARV(BANK_FRONT, repl_run_impl()); }

void turtle_start_impl(void);
__attribute__((noinline)) void turtle_start(void) { FARV(BANK_TURTLE, turtle_start_impl()); }

__attribute__((noinline)) obj prim_call(const struct prim *p)
{
    PROF(prim);
    return FAR(p->bank, p->fn());
}
