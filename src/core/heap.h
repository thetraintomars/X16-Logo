/* heap.h — node storage in banked RAM and the garbage collector. */
#ifndef HEAP_H
#define HEAP_H

#include "core/obj.h"

void     heap_init(uint8_t first_bank, uint8_t nbanks);
/* Phase C (modules, 2026-12-26): give the heap one more RAM bank (false
   if it has its 32 already), or take bank back from it if nothing lives
   there after a collection (false if something does, or it isn't a heap
   bank). An entry given back stays in the table as 0, "absent", so the
   handles of the banks after it don't change; heap_add_bank reuses it. */
bool     heap_add_bank(uint8_t bank);
bool     heap_drop_bank(uint8_t bank);
bool     heap_has_bank(uint8_t bank);   /* bank is one of the heap's */
uint16_t heap_size(void);
uint16_t heap_free(void);

/* Allocate a node. a, b, c are kept alive if this triggers a collection. */
obj node_new(uint8_t tag, obj a, obj b, obj c);
/* Allocate a node whose a, b hold raw data (numbers), not handles. */
obj node_new_data(uint8_t tag, uint16_t a, uint16_t b);

uint8_t node_tag(obj h);
uint8_t node_extra(obj h);
void    node_set_extra(obj h, uint8_t v);
obj     node_a(obj h);
obj     node_b(obj h);
obj     node_c(obj h);
void    node_set_a(obj h, obj v);
void    node_set_b(obj h, obj v);
void    node_set_c(obj h, obj v);
uint8_t node_byte(obj h, uint8_t off);
void    node_set_byte(obj h, uint8_t off, uint8_t v);

static inline bool is_node(obj o) { return !IS_FIX(o) && o >= FIRST_NODE; }
/* is_tag, is_cons, is_list, is_word, is_array and is_wordlike: one
   resident copy each (heap.c), not static inline. As static inline,
   every source file had its own out-of-line copy in its bank: 30 of
   is_tag alone, 2.8 KB in all (2026-12-26). LTO may still inline them
   where it pays. */
bool is_tag(obj o, uint8_t t);
bool is_cons(obj o);
bool is_list(obj o);
bool is_word(obj o);
bool is_array(obj o);
/* an array's number of members: a plain 16-bit number in field a (the GC
   doesn't trace it), so arrays can be longer than a fixnum */
static inline uint16_t array_len(obj a) { return node_a(a); }
/* a word or a number (anything with text: not a list, array, ...) */
bool is_wordlike(obj o);

/* Arrays (prims/array.c, code bank 6), through resident wrappers in
   far.c so the printer and reader can use them. i counts from 0. */
obj array_item(obj arr, uint16_t i);
obj list_to_array(obj list, int16_t origin);
obj array_to_list(obj arr);

#define car(x) node_a(x)
#define cdr(x) node_b(x)
obj      cons(obj a, obj d);
uint16_t list_length(obj l);

/* Append-at-end list builder. PROTECT(b.head) while building. */
typedef struct { obj head, tail; } lbuild;
void lb_init(lbuild *b);
void lb_add(lbuild *b, obj x);

/* ---- garbage collection ---------------------------------------------- */
void gc_collect(void);
void gc_mark(obj o);              /* mark o and everything reachable     */
void gc_mark_node_only(obj o);    /* mark o without tracing its fields   */
bool gc_is_marked(obj o);
void gc_unmark(obj o);
uint16_t gc_count(void);

/* C locals holding handles across an allocation must be protected. */
void    gc_protect(obj *p);
void    gc_unprotect(uint8_t n);
uint8_t gc_protect_depth(void);
void    gc_protect_restore(uint8_t depth);
#define PROTECT(x)   gc_protect(&(x))
#define UNPROTECT(n) gc_unprotect(n)

/* Host-only operation counters for profiling (LOGO_PROFILE=1 prints them). */
#if defined(HAL_HOST)
struct prof_counts {
    unsigned long node_rd, node_wr, alloc, stack, prim, treeify, user_call;
};
extern struct prof_counts prof;
#define PROF(field) (++prof.field)
#else
#define PROF(field) ((void)0)
#endif

/* Root hooks implemented by other core modules. */
void words_gc_mark(void);
void words_gc_prune(void);
void eval_gc_before(void);
void eval_gc_mark(void);

#endif
