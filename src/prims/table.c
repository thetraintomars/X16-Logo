/* table.c — the primitives' functions, banks and default inputs (resident). */
#include "prims/prims.h"
#include "prims/names.h"
#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/parse.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/word.h"

/* The entries are in prims.def. MATH: functions in arith.c
   (BANK_ARITH); PRIM: data/logic/misc (BANK_PRIMS); CTRL: handled by
   the evaluator itself. The name, its offset and the minimum and
   maximum inputs are in bank BANK_NAMES (names.c prim_infos). */
#define MATH(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_ARITH},
#define PRIM(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_PRIMS},
#define CTRL(n, c, d, lo, hi) {0, d, c, 0},
/* CTRLV: a variant of its control primitive, marked by bank 1
   (RUNRESULT is ASK's: prims/loops.c) */
#define CTRLV(n, c, d, lo, hi) {0, d, c, 1},
/* CTRLK: variant k of its control primitive (MAP ... are FOREACH's:
   prims/hof.c) */
#define CTRLK(n, c, d, lo, hi, k) {0, d, c, k},
#define TURT(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_TURTLE},
#define DAT2(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_DATA2},
#define LOOP(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_LOOPS},
#define REPL(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_REPL},
#define TST(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_TEST},
#define FLT(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_MATHS},
#define SND(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_SOUND},
#define G2(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_GRAPHICS2},   /* fill.c */
#define B10(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_MATHS},   /* streams.c */
#define WSP(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_WORKSPACE},
/* TRT: a turtle primitive run once per told turtle (far.c turtle_each) */
#define TRT(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_TURTLE_EACH},
/* W17: a primitive in BANK_WHEN (services/when.c) */
#define W17(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_PRIM_17},
/* MOT: a per-turtle primitive in BANK_MOTION (services/motion.c) */
#define MOT(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_MOTION_EACH},
#define B14(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_TURTLES},   /* tell.c */
#define INP(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_INPUT},     /* input.c */
#define VOI(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_PRIM_22},   /* voices.c */
#define MDL(n, f, d, lo, hi) {f, d, CTL_NONE, BANK_MODSTUB},   /* core/modstub.c: modules, prefix */

struct prim prims[] = {
#include "prims/prims.def"
};

const uint16_t nprims = sizeof prims / sizeof prims[0];

void prims_init(void)
{
    for (uint16_t i = 0; i < nprims; ++i) {
        obj b = word_bind(intern_cstr(prim_name(i)));
        node_set_b(b, mkfix(i));
    }
}

/* prim_name(i): primitive i's name, copied out of bank BANK_NAMES into
   a resident buffer, so any code may read it (banked code too, while
   its own bank is mapped). The buffer is reused by the next call. */
const char *prim_name(uint16_t i)
{
    static char name[PRIM_NAME_MAX + 1];
#if defined(HAL_X16)
    uint8_t saved = mem_bank_get();
    mem_bank_set(BANK_NAMES);
#endif
    const char *s = (const char *)&prim_names + prim_infos[i].name;
    uint8_t k = 0;
    while ((name[k] = s[k]) != 0)
        ++k;
#if defined(HAL_X16)
    mem_bank_set(saved);
#endif
    return name;
}

/* ---- helpers --------------------------------------------------------- */

/* default, minimum and maximum inputs of a primitive or procedure (for
   PF_VAR procedures from vinfo, see proc_define_impl in parse.c) */
__attribute__((noinline)) void procref_arity(obj p, uint8_t *dflt, uint8_t *min, uint8_t *max)
{
    if (IS_FIX(p)) {
        uint16_t i = (uint16_t)fixval(p);
        *dflt = prims[i].dflt;
#if defined(HAL_X16)
        uint8_t saved = mem_bank_get();
        mem_bank_set(BANK_NAMES);
#endif
        *min = prim_infos[i].min;
        *max = prim_infos[i].max;
#if defined(HAL_X16)
        mem_bank_set(saved);
#endif
        return;
    }
    uint8_t e = node_extra(p);
    if (!(e & PF_VAR)) {
        *dflt = *min = *max = e & PF_NARGS;
        return;
    }
    obj vinfo = car(proc_formals(p));
    uint16_t a = (uint16_t)fixval(car(vinfo));
    *min = (uint8_t)(a & 31);
    *dflt = (uint8_t)(a >> 5);
    *max = (uint8_t)fixval(car(cdr(vinfo)));
}

obj truth_obj(bool b) { return b ? w_true : w_false; }

bool arg_truth(uint8_t i)
{
    obj x = pargs[i];
    if (is_word(x)) {
        obj c = word_canon(x);
        if (c == w_true)
            return true;
        if (c == w_false)
            return false;
    }
    err_bad_input(x);
}

/* x as a whole number (a word like "2 or a float like 2.0 too), else an
   error naming x */
int32_t whole_of(obj x)
{
    num n;
    int32_t v;
    if (!num_of(x, &n) || !num_to_int(&n, &v))
        err_bad_input(x);
    return v;
}

int32_t arg_int(uint8_t i) { return whole_of(pargs[i]); }

static char *pt_buf;
static uint8_t pt_len;
static void pt_putc(char c)   /* resident: print_obj calls it (bank.h 5) */
{
    if (pt_len < 255)
        pt_buf[pt_len++] = c;
}

uint8_t print_text(obj x, char *buf)
{
    pt_buf = buf;
    pt_len = 0;
    print_obj(x, false, pt_putc);
    buf[pt_len] = 0;
    return pt_len;
}

bool quiet_arg(uint8_t i)
{
    if (pargc <= i || pargs[i] == NIL)
        return false;
    if (!is_word(pargs[i]) || word_canon(pargs[i]) != word_canon(intern_cstr("quiet")))
        err_bad_input(pargs[i]);
    return true;
}

/* a file name input, in code bank BANK_REPL (7), behind its stub
   (2026-12-29: out of resident RAM; files are opened a byte at a time
   slower than this costs). The text goes to txt_b (low RAM); its
   callees are resident or stubs. */
#if defined(HAL_X16)
__attribute__((section(".bank7.text.file_name_arg")))
#endif
BANKED_ENTRY char *file_name_arg_b(uint8_t i)
{
    obj x = pargs[i];
    if (!is_wordlike(x))   /* a number names a file too (UCBLogo) */
        err_bad_input(x);
    uint8_t n = obj_text(x, txt_b);
    if (n == 0)
        err_cant_open(BSTR("||"));   /* UCBLogo's words */
    if (n > HAL_NAME_MAX)
        err_bad_input(x);
    prefix_apply(txt_b);   /* SETPREFIX (repl.c) */
    return txt_b;
}
FAR_STUB(char *, file_name_arg, (uint8_t i), (i), BANK_REPL, file_name_arg_b)

uint8_t arg_text(uint8_t i, char *buf)
{
    obj x = pargs[i];
    if (!is_wordlike(x))
        err_bad_input(x);
    return obj_text(x, buf);
}

obj arg_list(uint8_t i)
{
    if (!is_list(pargs[i]))
        err_bad_input(pargs[i]);
    return pargs[i];
}
