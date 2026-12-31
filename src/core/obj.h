/*
 * obj.h — the universal Logo value type.
 *
 * Every Logo value is a 16-bit handle:
 *
 *   1xxx xxxx xxxx xxxx   fixnum: 15-bit signed integer stored in the handle
 *   0000 0000 0000 0000   NIL, the empty list
 *   0nnn nnnn nnnn nnnn   index of an 8-byte node in the banked-RAM heap
 *
 * Node layout (8 bytes):
 *   +0 tag   (bit 7 = GC mark)
 *   +1 extra (per-tag small data: flags, counts, chunk length)
 *   +2 a     (16 bits)
 *   +4 b     (16 bits)
 *   +6 c     (16 bits)
 */
#ifndef OBJ_H
#define OBJ_H

#include <stdbool.h>
#include <stdint.h>

typedef uint16_t obj;

#define NIL     ((obj)0)
#define UNBOUND ((obj)1)   /* variable has no value         */
#define NOVALUE ((obj)2)   /* a procedure produced no output */
#define FIRST_NODE 3

#define FIX_MIN (-16384)
#define FIX_MAX 16383
#define IS_FIX(o) (((o) & 0x8000u) != 0)
/* compile-time fixnum for small non-negative constants (switch labels) */
#define FIXC(v) ((obj)(0x8000u | (uint16_t)(v)))

#define AF_CELLS 0x80 /* T_ARRAY extra: members are Forth cells (above) */

static inline obj mkfix(int16_t v) { return (obj)(0x8000u | ((uint16_t)v & 0x7FFFu)); }
static inline int16_t fixval(obj o) { return (int16_t)((int16_t)(uint16_t)(o << 1) >> 1); }

/* Node tags. The comment gives the meaning of a / b / c. */
enum {
    T_FREE = 0,  /* a = next free                                         */
    T_SPECIAL,   /* UNBOUND / NOVALUE placeholders                        */
    T_CONS,      /* a = first, b = rest                                   */
    T_WORD,      /* a = name (T_STR), b = canonical word, c = aux:
                    stripped word for "x / :x, else binding (T_BIND)      */
    T_STR,       /* extra = chars here (0-4), bytes +2..+5, c = next chunk */
    T_BIND,      /* a = value, b = procedure, c = property list           */
    T_INT,       /* a = low 16 bits, b = high 16 bits of an int32         */
    T_FLOAT,     /* a, b = IEEE single-precision bits                     */
    T_PROC,      /* extra = PF_* flags | #input names, a = name (a template
                    list for APPLY templates), b = (formals . (lines . source)),
                    c = cache (gen . (binds . trees))                     */
    T_TCONST,    /* tree: literal, a = value                              */
    T_TVAR,      /* tree: variable, a = binding, b = word (for messages)  */
    T_TCALL,     /* tree: call, extra = #args n, a = procref; n <= 2: b, c =
                    arg trees (NIL if absent); n > 2: b = list of arg trees */
    T_ARRAY,     /* extra = tree height h, a = length (raw 16 bits), b = origin
                    (fixnum), c = root T_AVEC or NIL (see prims/array.c)  */
                 /* With AF_CELLS in extra (Logo with Forth: FORTHARRAY),
                    the members are 16-bit cells side by side in Forth's
                    data space instead, and c is 0x8000 | their address
                    less $A000: a fixnum to the collector, so it isn't
                    traced (trial, 2026-12-31, prims/array.c) */
    T_AVEC,      /* array tree node: a, b, c = members (height 0) or
                    subtrees (height > 0); NIL subtree = all []          */
    T__COUNT
};

/* Call tree flags (T_TCALL extra, above the number of inputs, at most
   31), and the line-start mark on any tree (parse.c proc_cache_impl):
   both only for error messages (error.c, unwind.c current_line) */
#define TC_NARGS 0x3F   /* number of inputs                                */
#define TC_LINE  0x40   /* first instruction of a line of a procedure      */
#define TC_INFIX 0x80   /* written as an operator: 1 / 0, not quotient 1 0 */

/* Procedure flags (T_PROC extra, above the number of input names) */
#define PF_RUN   0x80   /* body runs like RUN: its last value is the output */
#define PF_SLOTS 0x40   /* ? template: inputs ?1..?n, then ? (= ?1)         */
#define PF_VAR   0x20   /* optional / rest inputs: formals = (vinfo . items),
                           see proc_define_impl in parse.c                  */
#define PF_NARGS 0x1F   /* number of input names (at most 31)              */
/* PF_SLOTS without PF_RUN: a macro (.MACRO, .DEFMACRO), whose output
   list runs in its caller's place (eval.c K_MACRO) */
#define PF_MACRO PF_SLOTS
#define is_macro_flags(e) (((e) & (PF_RUN | PF_SLOTS)) == PF_MACRO)

/* Word flags (node extra) */
#define WF_CANON 0x01   /* this word is its own canonical (lower-case) form */
#define WF_QUOTE 0x02   /* "word                                           */
#define WF_COLON 0x04   /* :word                                           */
#define WF_PERM  0x08   /* never collected                                 */
#define WF_BURIED 0x10  /* procedure hidden from listings (BURY, library)  */
#define WF_TRACED 0x20  /* TRACE: calls, MAKE, PPROP reported (core/debug.c) */
#define WF_STEPPED 0x40 /* STEP: each line shown, then waits (core/debug.c) */
#define WF_BARRED 0x80  /* read with |...| ("|(|): RUNPARSE keeps it whole.
                           On the interned word, so any copy of that text
                           is kept whole while it exists (UCBLogo marks
                           each occurrence)                              */

#endif
