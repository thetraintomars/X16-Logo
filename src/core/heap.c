/*
 * heap.c — nodes in banked RAM, addressed by 16-bit handles.
 *
 * Storage is planar (see heapraw.h): 1024 nodes per 8 KB bank, one 1 KB
 * plane per node byte, so a field lives at  plane + (handle & $3FF)  in
 * bank  heap_banks[handle >> 10].
 *
 * Mark-and-sweep collector. Mark bit = bit 7 of the tag byte. Marking uses
 * a small explicit stack; if it overflows, the heap is rescanned for marked
 * nodes with unmarked children until nothing changes (no C recursion).
 *
 * The public accessors restore the RAM bank they found, so banked code may
 * call them; they are kept out of line so the optimiser can never copy a
 * bank switch into banked code (see core/bank.h).
 */
#include <string.h>

#include "core/heap.h"
#include "core/error.h"
#include "core/heapraw.h"
#include "core/word.h"
#include "hal/hal.h"

#define BANKSAFE __attribute__((noinline))

/* heap bank k is RAM bank heap_banks[k] (heapraw.h). On the X16 it is
   at a fixed address, $9EE0, given by logo.ld: a lookup in
   core/raw_x16.s takes a cycle more if the table crosses a page, and
   aligning it here cost up to 31 bytes of padding. */
#if !defined(HAL_X16)
uint8_t heap_banks[32];
#endif
/* number of handle slots, incl. reserved 0-2 (a whole number of 1024-node
   banks). In zero page, and not static: core/raw_x16.s's mark reads it */
ZEROPAGE uint16_t heap_n;
#if defined(HAL_X16)
obj      freelist;   /* also core/raw_x16.s's node_new */
uint16_t nfree;
_Static_assert(T_CONS == 2, "raw_x16.s's cons uses T_CONS = 2");
#else
static obj      freelist;
static uint16_t nfree;
#endif
static uint16_t ngc;
/* Lazy sweeping (Tim, 2026-12-27): a collection the allocator starts
   only marks, and each time the free list runs low the next bank is
   swept (node_alloc_low), so the pause is the mark and the sweep is
   spread out, ~6 ms a bank. sweep_k is the next bank to sweep, heap_n
   >> 10 when none is left. Until a bank is swept its live nodes keep
   their mark bit, which every tag read drops (node_tag, hraw_tag). */
static uint8_t sweep_k;

#if defined(HAL_HOST)
struct prof_counts prof;

/* LOGO_GC_STRESS=1 (host only, an audit tool): collect before every
   allocation, and stop at once if code reads or writes a node that has
   been freed. A C local holding a handle across an allocation without
   PROTECT then fails on the first test that reaches it, instead of
   rarely and silently. Slow: run with a small heap (LOGO_BANKS=8). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int gc_stress = -1;   /* -1: not read from the environment yet */
static bool stress_on(void)
{
    if (gc_stress < 0)
        gc_stress = getenv("LOGO_GC_STRESS") != NULL;
    return gc_stress;
}
static void check_live(obj h, const char *what)
{
    if (stress_on() && (HPL(hraw_map(h), P_TAG) & 0x7F) == T_FREE) {
        fprintf(stderr, "LOGO_GC_STRESS: %s of freed node %u\n", what, h);
        abort();
    }
}
#define CHECK_LIVE(h, what) check_live(h, what)
#else
#define CHECK_LIVE(h, what) ((void)0)
#endif

/* which of a/b/c (bits 0/1/2) hold handles, per tag. volatile: without
   it the compiler turns push_mark's "!gc_trace_mask[t]" into a bit test,
   (1 << t) & mask, and on the 6502 that variable shift is a call to the
   16-bit shift helper for every node marked (Step 9b profile); a table
   read is one indexed load. Not static: core/raw_x16.s's mark reads it
   too (gc_trace_mask). */
const volatile uint8_t gc_trace_mask[T__COUNT] = {
    [T_FREE] = 0, [T_SPECIAL] = 0, [T_CONS] = 3, [T_WORD] = 7, [T_STR] = 4,
    [T_BIND] = 7, [T_INT] = 0, [T_FLOAT] = 0, [T_PROC] = 7, [T_TCONST] = 1,
    [T_TVAR] = 3, [T_TCALL] = 7, [T_ARRAY] = 4, [T_AVEC] = 7,
};

static void init_node(volatile uint8_t *p, uint8_t tag, obj a, obj b, obj c)
{
    HPL(p, P_TAG) = tag;
    HPL(p, P_EXTRA) = 0;
    hraw_set16(p, P_ALO, a);
    hraw_set16(p, P_BLO, b);
    hraw_set16(p, P_CLO, c);
}

void heap_init(uint8_t first_bank, uint8_t nbanks)
{
    /* entries past nbanks are left as they are (on the X16 the table
       isn't cleared at start-up): everything reads only entries below
       heap_n >> 10, and heap_add_bank writes an entry before counting
       it */
    for (uint8_t k = 0; k < nbanks && k < 32; ++k)
        heap_banks[k] = (uint8_t)(first_bank + k);
    uint32_t n = (uint32_t)nbanks * 1024u;
    heap_n = n > 32768u ? 32768u : (uint16_t)n;

    uint8_t saved = mem_bank_get();
    init_node(hraw_map(UNBOUND), T_SPECIAL, NIL, NIL, NIL);
    init_node(hraw_map(NOVALUE), T_SPECIAL, NIL, NIL, NIL);

    freelist = NIL;
    nfree = 0;
    for (uint16_t h = heap_n - 1; h >= FIRST_NODE; --h) {
        init_node(hraw_map(h), T_FREE, freelist, NIL, NIL);
        freelist = h;
        ++nfree;
    }
    sweep_k = (uint8_t)(heap_n >> 10);   /* nothing to sweep */
    mem_bank_set(saved);
}

/* The bank-mapping parts of heap_add_bank and heap_drop_bank: resident,
   as they map the bank into the window banked code runs from. */
/* a bank's nodes all free (only the tags matter: the sweep links them) */
static __attribute__((noinline)) void clear_tags(uint8_t bank)
{
    uint8_t saved = mem_bank_get();
    mem_bank_set(bank);
    memset((void *)MEM_WINDOW, T_FREE, 1024);
    mem_bank_set(saved);
}

/* nothing lives in the bank: every tag T_FREE */
static __attribute__((noinline)) bool bank_empty(uint8_t bank)
{
    uint8_t saved = mem_bank_get();
    mem_bank_set(bank);
    uint16_t i = 0;
    while (i < 1024 && MEM_WINDOW[i] == T_FREE)
        ++i;
    mem_bank_set(saved);
    return i == 1024;
}

/* The rest, rarely run (modules: core/module.c), in that file's bank
   (BANK_MODULES). */
#if defined(HAL_X16)
#define HEAP_RARE __attribute__((section(".bank24.text"), noinline))
#else
#define HEAP_RARE __attribute__((noinline))
#endif

HEAP_RARE bool heap_add_bank(uint8_t bank)
{
    uint8_t n = (uint8_t)(heap_n >> 10), k = 0;
    while (k < n && heap_banks[k])
        ++k;   /* the first absent entry, else a new one at the end */
    if (k == 32)
        return false;
    clear_tags(bank);
    heap_banks[k] = bank;
    if (k == n)
        heap_n += 1024;
    gc_collect();   /* the sweep puts its nodes on the free list */
    return true;
}

HEAP_RARE bool heap_has_bank(uint8_t bank)
{
    for (uint8_t k = 0; k < (uint8_t)(heap_n >> 10); ++k)
        if (heap_banks[k] == bank)
            return true;
    return false;
}

HEAP_RARE bool heap_drop_bank(uint8_t bank)
{
    uint8_t n = (uint8_t)(heap_n >> 10), k = 1;   /* never bank 0: NIL... */
    while (k < n && heap_banks[k] != bank)
        ++k;
    if (k >= n)
        return false;
    gc_collect();
    if (!bank_empty(bank))   /* the tag plane: a live node */
        return false;
    heap_banks[k] = 0;
    while (n > 1 && !heap_banks[n - 1])   /* absent at the end: drop them */
        --n;
    heap_n = (uint16_t)n << 10;
    gc_collect();   /* a free list without that bank's nodes */
    return true;
}

uint16_t heap_size(void) { return heap_n - FIRST_NODE; }
static void finish_sweep(void);
/* resident, never inlined into banked code: it maps heap banks */
__attribute__((noinline)) uint16_t heap_free(void)   /* exact: the banks not swept yet are swept */
{
    uint8_t saved = mem_bank_get();
    finish_sweep();
    mem_bank_set(saved);
    return nfree;
}
uint16_t gc_count(void) { return ngc; }

/* ---- allocation ------------------------------------------------------ */

#define RESERVE 64   /* keep some nodes back so error recovery can run */

#if defined(HAL_X16)
obj nn_roots[3];   /* node_new's handles while it collects (raw_x16.s) */
#else
static obj nn_roots[3];
#endif

static void gc_mark_only(void);
static bool sweep_next(void);

/* RESERVE or fewer nodes free: sweep the next bank, or, with every bank
   swept, collect (marking only, then sweeping banks until there are
   enough), or stop with "Out of space". Also raw_x16.s's node_new and
   cons, with the new node's handles in nn_roots. */
__attribute__((noinline)) void node_alloc_low(void)
{
    uint8_t saved = mem_bank_get();
    bool marked = false;
    while (nfree <= RESERVE) {
        if (sweep_next())
            continue;
        if (marked)
            break;   /* every bank swept since marking: too little */
        gc_mark_only();
        marked = true;
    }
    mem_bank_set(saved);
    if (nfree <= RESERVE) {
        if (!freelist)
            err_simple(1, "Out of space");
        /* let this allocation through, but stop the program */
        if (nfree <= RESERVE / 2)
            err_simple(1, "Out of space");
    }
}

/* leaves a heap bank mapped; callers restore */
static obj alloc_raw(void)
{
    PROF(alloc);
#if defined(HAL_HOST)
    if (stress_on()) {   /* the allocator's own kind of collection */
        uint8_t saved = mem_bank_get();
        gc_mark_only();
        mem_bank_set(saved);
    }
#endif
    if (nfree <= RESERVE)
        node_alloc_low();
    obj h = freelist;
    freelist = hraw_a(h);
    --nfree;
    return h;
}

#if !defined(HAL_X16)   /* on the X16, node_new and cons are in raw_x16.s */
BANKSAFE obj node_new(uint8_t tag, obj a, obj b, obj c)
{
    uint8_t saved = mem_bank_get();
    nn_roots[0] = a;
    nn_roots[1] = b;
    nn_roots[2] = c;
    obj h = alloc_raw();
    nn_roots[0] = nn_roots[1] = nn_roots[2] = NIL;
    init_node(hraw_map(h), tag, a, b, c);
    mem_bank_set(saved);
    return h;
}
#endif

BANKSAFE obj node_new_data(uint8_t tag, uint16_t a, uint16_t b)
{
    uint8_t saved = mem_bank_get();
    obj h = alloc_raw();
    init_node(hraw_map(h), tag, a, b, NIL);
    mem_bank_set(saved);
    return h;
}

/* ---- accessors ------------------------------------------------------- */

BANKSAFE uint8_t node_byte(obj h, uint8_t plane)
{
    PROF(node_rd);
    uint8_t saved = mem_bank_get();
    CHECK_LIVE(h, "read");
    uint8_t v = HPL(hraw_map(h), plane);
    mem_bank_set(saved);
    return v;
}

/* A word's text: chunks (T_STR) of up to 4 bytes (extra: how many) in
   planes a.lo .. b.hi, the next chunk in c. Each chunk is read with its
   bank mapped once, not through node_byte for every byte: ITEM, COUNT,
   FIRST and the rest copy a word's text each time (F7, 2026-12-23).
   buf may itself be in the banked window (a code bank's text), so it is
   only touched with the caller's bank back. */
static obj str_chunk(obj s, uint8_t *n, char *c4)
{
    uint8_t saved = mem_bank_get();
    volatile uint8_t *p = hraw_map(s);
    *n = HPL(p, P_EXTRA);
    char a = (char)HPL(p, P_ALO), b = (char)HPL(p, P_AHI);
    char c = (char)HPL(p, P_BLO), d = (char)HPL(p, P_BHI);
    obj next = hraw_16(p, P_CLO);
    mem_bank_set(saved);
    c4[0] = a;
    c4[1] = b;
    c4[2] = c;
    c4[3] = d;
    return next;
}

BANKSAFE uint8_t str_copy(obj s, char *buf)
{
    uint8_t len = 0, n;
    char c4[4];
    while (s != NIL) {
        s = str_chunk(s, &n, c4);
        for (uint8_t k = 0; k < n && len < WORD_MAX; ++k)
            buf[len++] = c4[k];
    }
    buf[len] = 0;
    return len;
}

/* is the text s buf (low: buf in lower case)? For intern (word.c). */
BANKSAFE bool str_eq(obj s, const char *buf, uint8_t len, bool low)
{
    uint8_t pos = 0, n;
    char c4[4];
    while (s != NIL) {
        s = str_chunk(s, &n, c4);
        if (pos + n > len)
            return false;
        for (uint8_t k = 0; k < n; ++k) {
            char c = buf[pos + k];
            if (low && c >= 'A' && c <= 'Z')
                c = (char)(c + 32);
            if (c4[k] != c)
                return false;
        }
        pos = (uint8_t)(pos + n);
    }
    return pos == len;
}

BANKSAFE void node_set_byte(obj h, uint8_t plane, uint8_t v)
{
    PROF(node_wr);
    uint8_t saved = mem_bank_get();
    CHECK_LIVE(h, "write");
    HPL(hraw_map(h), plane) = v;
    mem_bank_set(saved);
}

#if !defined(HAL_X16)
/* on the X16 node_tag/extra/a/b/c are in core/raw_x16.s */
static BANKSAFE obj rd_field(obj h, uint8_t lo)
{
    PROF(node_rd);
    uint8_t saved = mem_bank_get();
    CHECK_LIVE(h, "read");
    obj v = hraw_16(hraw_map(h), lo);
    mem_bank_set(saved);
    return v;
}

#endif

static BANKSAFE void wr_field(obj h, uint8_t lo, obj v)
{
    PROF(node_wr);
    uint8_t saved = mem_bank_get();
    CHECK_LIVE(h, "write");
    hraw_set16(hraw_map(h), lo, v);
    mem_bank_set(saved);
}

#if !defined(HAL_X16)
uint8_t node_tag(obj h) { return node_byte(h, P_TAG) & 0x7F; }
uint8_t node_extra(obj h) { return node_byte(h, P_EXTRA); }
obj node_a(obj h) { return rd_field(h, P_ALO); }
obj node_b(obj h) { return rd_field(h, P_BLO); }
obj node_c(obj h) { return rd_field(h, P_CLO); }
#endif
bool is_tag(obj o, uint8_t t) { return is_node(o) && node_tag(o) == t; }
bool is_cons(obj o) { return is_tag(o, T_CONS); }
bool is_list(obj o) { return o == NIL || is_cons(o); }
bool is_word(obj o) { return is_tag(o, T_WORD); }
bool is_array(obj o) { return is_tag(o, T_ARRAY); }
bool is_wordlike(obj o)
{
    if (IS_FIX(o))
        return true;
    if (!is_node(o))
        return false;
    uint8_t t = node_tag(o);
    return t == T_WORD || t == T_INT || t == T_FLOAT;
}

void node_set_extra(obj h, uint8_t v) { node_set_byte(h, P_EXTRA, v); }
void node_set_a(obj h, obj v) { wr_field(h, P_ALO, v); }
void node_set_b(obj h, obj v) { wr_field(h, P_BLO, v); }
void node_set_c(obj h, obj v) { wr_field(h, P_CLO, v); }

#if !defined(HAL_X16)
obj cons(obj a, obj d) { return node_new(T_CONS, a, d, NIL); }
#endif

uint16_t list_length(obj l)
{
    uint16_t n = 0;
    for (; l != NIL; l = cdr(l))
        ++n;
    return n;
}

void lb_init(lbuild *b) { b->head = b->tail = NIL; }

void lb_add(lbuild *b, obj x)
{
    obj c = cons(x, NIL);
    if (b->head == NIL)
        b->head = c;
    else
        node_set_b(b->tail, c);
    b->tail = c;
}

/* ---- protection stack ------------------------------------------------ */

#define PROT_MAX 96
static obj *prot[PROT_MAX];
static uint8_t nprot;

void gc_protect(obj *p)
{
    if (nprot >= PROT_MAX)
        err_simple(0, "Internal error: protect overflow");
    prot[nprot++] = p;
}
void gc_unprotect(uint8_t n) { nprot -= n; }
uint8_t gc_protect_depth(void) { return nprot; }
void gc_protect_restore(uint8_t depth) { nprot = depth; }

/* ---- marking (only during gc_collect, which restores the bank) -------- */

/*
 * Mark: a node reachable from a root gets bit 7 of its tag set. A node
 * whose tag has handle fields (gc_trace_mask) is pushed on a small mark
 * stack when it is marked, and drain() then marks what its fields point
 * at, and so on until the stack is empty: no C recursion (the 6502's
 * stack is 256 bytes). When the mark stack is full a node is marked but
 * not pushed and gc_movf is set; finish_overflow() then scans the whole
 * heap for marked nodes whose fields may not have been followed.
 *
 * On the X16 push_mark, trace_fields and drain are in assembly
 * (core/raw_x16.s heap_push_mark, heap_trace_fields, heap_drain): with
 * the sweep in assembly too, the mark is the larger part of a collection
 * once a program holds much data (Step 9b). The C versions below are the
 * host build's, and the specification: the X16 ones must mark exactly
 * the same nodes (the order may differ; only the set of marked nodes
 * matters). The mark stack's handles are kept as two byte arrays (low
 * and high bytes) so the assembly reaches an entry with one index.
 */
#define MSTK 64
ZEROPAGE uint8_t gc_msp;     /* entries on the mark stack */
uint8_t gc_mstk_lo[MSTK];    /* the mark stack: handles' low bytes ... */
uint8_t gc_mstk_hi[MSTK];    /* ... and high bytes */
uint8_t gc_movf;             /* 1: a node was marked but not pushed */

static inline bool is_heap_ptr(obj o) { return !IS_FIX(o) && o >= FIRST_NODE && o < heap_n; }

#if defined(HAL_X16)
void heap_push_mark(obj o);
void heap_trace_fields(obj o);
void heap_drain(void);
#define push_mark heap_push_mark
#define trace_fields heap_trace_fields
#define drain heap_drain
#else
/* mark o if it is an unmarked node; push it if it has handle fields */
static void push_mark(obj o)
{
    if (!is_heap_ptr(o))
        return;
    volatile uint8_t *p = hraw_map(o);
    uint8_t t = HPL(p, P_TAG);
    if (t & 0x80)
        return;   /* marked already: its fields are (or will be) followed */
    HPL(p, P_TAG) = t | 0x80;
    if (!gc_trace_mask[t])
        return;   /* no handle fields: nothing to follow */
    if (gc_msp < MSTK) {
        gc_mstk_lo[gc_msp] = (uint8_t)o;
        gc_mstk_hi[gc_msp++] = (uint8_t)(o >> 8);
    } else {
        gc_movf = 1;
    }
}

/* mark what o's handle fields point at. All three are read before any
   is marked: push_mark maps other banks. */
static void trace_fields(obj o)
{
    volatile uint8_t *p = hraw_map(o);
    uint8_t m = gc_trace_mask[HPL(p, P_TAG) & 0x7F];
    obj a = hraw_16(p, P_ALO), b = hraw_16(p, P_BLO), c = hraw_16(p, P_CLO);
    if (m & 1) push_mark(a);
    if (m & 2) push_mark(b);
    if (m & 4) push_mark(c);
}

/* follow the fields of everything on the mark stack, until it is empty */
static void drain(void)
{
    while (gc_msp) {
        --gc_msp;
        trace_fields((obj)(gc_mstk_lo[gc_msp] | gc_mstk_hi[gc_msp] << 8));
    }
}
#endif

void gc_mark(obj o)
{
    push_mark(o);
    drain();
}

void gc_mark_node_only(obj o)
{
    if (is_heap_ptr(o))
        HPL(hraw_map(o), P_TAG) |= 0x80;
}

bool gc_is_marked(obj o) { return is_heap_ptr(o) && (HPL(hraw_map(o), P_TAG) & 0x80); }

void gc_unmark(obj o)
{
    if (is_heap_ptr(o))
        HPL(hraw_map(o), P_TAG) &= 0x7F;
}

static void finish_overflow(void)
{
    while (gc_movf) {
        gc_movf = 0;
        for (uint16_t h = FIRST_NODE; h < heap_n; ++h) {
            uint8_t t = HPL(hraw_map(h), P_TAG);
            if ((t & 0x80) && gc_trace_mask[t & 0x7F]) {
                trace_fields(h);
                drain();
            }
        }
    }
}

/* ---- sweeping (only during gc_collect, which restores the bank) ------- */

/* Sweep heap bank k (nodes k*1024 .. k*1024+1023; bank 0 from
   FIRST_NODE): unmark the marked nodes and put the others on the free
   list, highest handle first, so the list comes out in handle order and
   allocation fills the heap from the bottom up. The bank is mapped once
   for its 1024 nodes and each node is reached by its index into the
   planes (heapraw.h): mapping each node through hraw_map made the sweep
   ~85% of a collection (Step 9b, x16emu profile). Each bank's sweep
   stands alone (its only state is freelist and nfree), so a sweep could
   later be spread over frames, a bank at a time. */
#if defined(HAL_X16)
/* in assembly (core/raw_x16.s), on freelist and nfree */
void heap_sweep_bank(uint8_t k);
#define sweep_bank heap_sweep_bank
#else
static void sweep_bank(uint8_t k)
{
    mem_bank_set(heap_banks[k]);
    volatile uint8_t *tag = MEM_WINDOW + ((uint16_t)P_TAG << 10);
    volatile uint8_t *alo = MEM_WINDOW + ((uint16_t)P_ALO << 10);
    volatile uint8_t *ahi = MEM_WINDOW + ((uint16_t)P_AHI << 10);
    obj fl = freelist;
    uint16_t nf = nfree;
    uint16_t base = (uint16_t)k << 10;
    uint16_t lo = k ? 0 : FIRST_NODE;
    for (uint16_t i = 1024; i-- > lo;) {
        uint8_t t = tag[i];
        if (t & 0x80) {
            tag[i] = t & 0x7F;
        } else {
            tag[i] = T_FREE;
            alo[i] = (uint8_t)fl;
            ahi[i] = (uint8_t)(fl >> 8);
            fl = base | i;
            ++nf;
        }
    }
    freelist = fl;
    nfree = nf;
}
#endif

static void sweep_all(void)
{
    freelist = NIL;
    nfree = 0;
    for (uint8_t k = (uint8_t)(heap_n >> 10); k-- > 0;)
        if (heap_banks[k])   /* 0: absent, given back (heap_drop_bank) */
            sweep_bank(k);
    sweep_k = (uint8_t)(heap_n >> 10);
}

/* the lazy sweep's next bank, lowest first, so allocation still fills
   the heap from the bottom up; false when every bank is swept. Leaves a
   heap bank mapped. */
static __attribute__((noinline)) bool sweep_next(void)
{
    uint8_t n = (uint8_t)(heap_n >> 8) >> 2;   /* heap_n >> 10, a byte shift */
    for (uint8_t k; (k = sweep_k) < n;) {
        ++sweep_k;
        if (heap_banks[k]) {   /* 0: absent (heap_drop_bank) */
            sweep_bank(k);
            return true;
        }
    }
    return false;
}

/* the banks a mark-only collection left: before another mark (a node
   still marked from the last one wouldn't be followed again), and for
   an exact free count. Leaves a heap bank mapped. */
static __attribute__((noinline)) void finish_sweep(void)
{
    while (sweep_next())
        ;
}

#if defined(HAL_HOST)
/* LOGO_GC_CHECK=1 (host only, an audit tool): sweep each collection both
   ways, the bank-at-a-time sweep above and the simple node-at-a-time one
   it replaced, from copies of the same marked heap, and stop at once
   unless the heaps, free list and free count come out identical. */
static void sweep_simple(void)
{
    freelist = NIL;
    nfree = 0;
    for (uint16_t h = heap_n - 1; h >= FIRST_NODE; --h) {
        if (!heap_banks[h >> 10])
            continue;   /* absent (heap_drop_bank) */
        volatile uint8_t *p = hraw_map(h);
        uint8_t t = HPL(p, P_TAG);
        if (t & 0x80) {
            HPL(p, P_TAG) = t & 0x7F;
        } else {
            HPL(p, P_TAG) = T_FREE;
            hraw_set16(p, P_ALO, freelist);
            freelist = h;
            ++nfree;
        }
    }
}

static void heap_copy(uint8_t *buf, bool out)
{
    for (uint8_t k = 0; k < (uint8_t)(heap_n >> 10); ++k) {
        if (!heap_banks[k])
            continue;
        mem_bank_set(heap_banks[k]);
        uint8_t *w = (uint8_t *)MEM_WINDOW, *b = buf + (size_t)k * BANK_SIZE;
        if (out)
            memcpy(b, w, BANK_SIZE);
        else
            memcpy(w, b, BANK_SIZE);
    }
}

static void sweep(void)
{
    static int check = -1;
    if (check < 0)
        check = getenv("LOGO_GC_CHECK") != NULL;
    if (!check) {
        sweep_all();
        return;
    }
    size_t size = (size_t)(heap_n >> 10) * BANK_SIZE;
    uint8_t *marked = malloc(size), *simple = malloc(size), *now = malloc(size);
    if (!marked || !simple || !now)
        abort();
    heap_copy(marked, true);
    sweep_simple();
    obj fl = freelist;
    uint16_t nf = nfree;
    heap_copy(simple, true);
    heap_copy(marked, false);
    sweep_all();
    heap_copy(now, true);
    if (memcmp(simple, now, size) || fl != freelist || nf != nfree) {
        fprintf(stderr, "LOGO_GC_CHECK: the sweeps differ (free list %u/%u, free %u/%u)\n", fl,
                freelist, nf, nfree);
        abort();
    }
    free(marked);
    free(simple);
    free(now);
}
#else
#define sweep sweep_all
#endif

/* mark everything reachable (the sweep comes after); leaves a heap
   bank mapped */
static __attribute__((noinline)) void gc_mark_all(void)
{
    finish_sweep();
    ++ngc;
    eval_gc_before();

    for (uint8_t i = 0; i < nprot; ++i)
        gc_mark(*prot[i]);
    for (uint8_t i = 0; i < 3; ++i)
        gc_mark(nn_roots[i]);
    words_gc_mark();
    eval_gc_mark();
    finish_overflow();
    words_gc_prune();
    finish_overflow();
}

/* the allocator's collection: mark, then leave every bank to the lazy
   sweep (node_alloc_low), so the free list starts empty */
static void gc_mark_only(void)
{
    gc_mark_all();
    freelist = NIL;
    nfree = 0;
    sweep_k = 0;
}

/* a whole collection, swept at once (RECYCLE, GC, the module commands):
   the free count is exact after it */
BANKSAFE void gc_collect(void)
{
    uint8_t saved = mem_bank_get();
    gc_mark_all();
    sweep();
    mem_bank_set(saved);
}
