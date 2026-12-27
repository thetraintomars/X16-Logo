/* names_kinds.inc — included in pairs around an include of prims.def:
   the first turns every kind of entry into PN_ITEM(name), the second
   takes those macros away again (names.h, names.c). */
#ifndef PN_KINDS_ON
#define PN_KINDS_ON
#define MATH(n, f, d, lo, hi) PN_ITEM(n, lo, hi)
#define PRIM(n, f, d, lo, hi) PN_ITEM(n, lo, hi)
#define CTRL(n, c, d, lo, hi) PN_ITEM(n, lo, hi)
#define CTRLV(n, c, d, lo, hi) PN_ITEM(n, lo, hi)
#define CTRLK(n, c, d, lo, hi, k) PN_ITEM(n, lo, hi)
#define TURT(n, f, d, lo, hi) PN_ITEM(n, lo, hi)
#define DAT2(n, f, d, lo, hi) PN_ITEM(n, lo, hi)
#define LOOP(n, f, d, lo, hi) PN_ITEM(n, lo, hi)
#define REPL(n, f, d, lo, hi) PN_ITEM(n, lo, hi)
#define TST(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define FLT(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define SND(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define G2(n, f, d, lo, hi)   PN_ITEM(n, lo, hi)
#define B10(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define WSP(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define TRT(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define MOT(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define W17(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define B14(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define INP(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define VOI(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#define MDL(n, f, d, lo, hi)  PN_ITEM(n, lo, hi)
#else
#undef PN_KINDS_ON
#undef MATH
#undef PRIM
#undef CTRL
#undef CTRLV
#undef CTRLK
#undef TURT
#undef DAT2
#undef LOOP
#undef REPL
#undef TST
#undef FLT
#undef SND
#undef G2
#undef B10
#undef WSP
#undef TRT
#undef MOT
#undef W17
#undef B14
#undef INP
#undef VOI
#undef MDL
#endif
