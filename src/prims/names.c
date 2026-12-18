/* names.c — the primitives' names and input limits, in code bank BANK_NAMES (19), out
   of resident RAM. Read them with prim_name() (table.c), which copies
   one out of the bank; names.h explains the layout. */
#if defined(HAL_X16)
#pragma clang section rodata = ".bank19.rodata"
#endif
#include "prims/names.h"

/* every name fits prim_name's buffer */
#define PN_ITEM(n, lo, hi) _Static_assert(sizeof n <= PRIM_NAME_MAX + 1, "primitive name too long");
#include "prims/names_kinds.inc"
#include "prims/prims.def"
#include "prims/names_kinds.inc"
#undef PN_ITEM

#define PN_ITEM(n, lo, hi) n,
const struct prim_name_layout prim_names = {
#include "prims/names_kinds.inc"
#include "prims/prims.def"
#include "prims/names_kinds.inc"
};
#undef PN_ITEM

#include "prims/prims.h"
#define PN_ITEM(n, lo, hi) {PN_OFFSET, lo, hi},
const struct prim_info prim_infos[] = {
#include "prims/names_kinds.inc"
#include "prims/prims.def"
#include "prims/names_kinds.inc"
};
#undef PN_ITEM
