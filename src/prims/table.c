/* table.c — names and input counts of all primitives (resident). */
#include "prims/prims.h"
#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/parse.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/word.h"

/* MATH: functions in arith.c (BANK_ARITH); PRIM: data/logic/misc
   (BANK_PRIMS); CTRL: handled by the evaluator itself */
#define MATH(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_ARITH}
#define PRIM(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_PRIMS}
#define CTRL(n, c, d, lo, hi) {n, 0, d, lo, hi, c, 0}
#define TURT(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_TURTLE}
#define DAT2(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_DATA2}
#define LOOP(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_LOOPS}
#define REPL(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_REPL}
#define CTL9(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_CONTROL}
#define FLT(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_MATHS}
#define SND(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_SOUND}
#define G2(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_GRAPHICS2}   /* fill.c */
#define B10(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_MATHS}   /* streams.c */
#define WSP(n, f, d, lo, hi) {n, f, d, lo, hi, CTL_NONE, BANK_WORKSPACE}

const struct prim prims[] = {
    /* fixed indexes (see prims.h) */
    [P_SUM]            = MATH("sum", p_sum, 2, 0, REST),
    [P_DIFFERENCE]     = MATH("difference", p_difference, 2, 2, 2),
    [P_PRODUCT]        = MATH("product", p_product, 2, 0, REST),
    [P_QUOTIENT]       = MATH("quotient", p_quotient, 2, 1, 2),
    [P_MINUS]          = MATH("minus", p_minus, 1, 1, 1),
    [P_EQUALP]         = PRIM("equalp", p_equalp, 2, 2, 2),
    [P_NOTEQUALP]      = PRIM("notequalp", p_notequalp, 2, 2, 2),
    [P_LESSP]          = PRIM("lessp", p_lessp, 2, 2, 2),
    [P_GREATERP]       = PRIM("greaterp", p_greaterp, 2, 2, 2),
    [P_LESSEQUALP]     = PRIM("lessequalp", p_lessequalp, 2, 2, 2),
    [P_GREATEREQUALP]  = PRIM("greaterequalp", p_greaterequalp, 2, 2, 2),
    /* named "{", which the reader never makes into a word: the parser
       turns an array literal in code into a call to it (parse.c) */
    [P_ARRAYLIT]       = DAT2("{", p_arraylit, 1, 1, 1),

    /* arithmetic */
    MATH("remainder", p_remainder, 2, 2, 2),
    MATH("modulo", p_modulo, 2, 2, 2),
    MATH("abs", p_abs, 1, 1, 1),
    MATH("int", p_int, 1, 1, 1),
    MATH("round", p_round, 1, 1, 1),
    MATH("sqrt", p_sqrt, 1, 1, 1),
    FLT("power", p_power, 2, 2, 2),
    MATH("random", p_random, 1, 1, 1),
    FLT("sin", p_sin, 1, 1, 1),
    FLT("cos", p_cos, 1, 1, 1),
    FLT("arctan", p_arctan, 1, 1, 2),
    FLT("radsin", p_radsin, 1, 1, 1),
    FLT("radcos", p_radcos, 1, 1, 1),
    FLT("radarctan", p_radarctan, 1, 1, 2),
    FLT("exp", p_exp, 1, 1, 1),
    FLT("ln", p_ln, 1, 1, 1),
    FLT("log10", p_log10, 1, 1, 1),
    MATH("form", p_form, 3, 3, 3),

    /* predicates and logic */
    PRIM("equal?", p_equalp, 2, 2, 2),
    PRIM("notequal?", p_notequalp, 2, 2, 2),
    PRIM("less?", p_lessp, 2, 2, 2),
    PRIM("greater?", p_greaterp, 2, 2, 2),
    PRIM("lessequal?", p_lessequalp, 2, 2, 2),
    PRIM("greaterequal?", p_greaterequalp, 2, 2, 2),
    PRIM("numberp", p_numberp, 1, 1, 1),
    PRIM("number?", p_numberp, 1, 1, 1),
    PRIM("wordp", p_wordp, 1, 1, 1),
    PRIM("word?", p_wordp, 1, 1, 1),
    PRIM("listp", p_listp, 1, 1, 1),
    PRIM("list?", p_listp, 1, 1, 1),
    PRIM("emptyp", p_emptyp, 1, 1, 1),
    PRIM("empty?", p_emptyp, 1, 1, 1),
    PRIM("and", p_and, 2, 0, REST),
    PRIM("or", p_or, 2, 0, REST),
    PRIM("not", p_not, 1, 1, 1),

    /* words and lists */
    PRIM("first", p_first, 1, 1, 1),
    PRIM("butfirst", p_butfirst, 1, 1, 1),
    PRIM("bf", p_butfirst, 1, 1, 1),
    PRIM("last", p_last, 1, 1, 1),
    PRIM("butlast", p_butlast, 1, 1, 1),
    PRIM("bl", p_butlast, 1, 1, 1),
    PRIM("fput", p_fput, 2, 2, 2),
    PRIM("lput", p_lput, 2, 2, 2),
    PRIM("list", p_list, 2, 0, REST),
    PRIM("sentence", p_sentence, 2, 0, REST),
    PRIM("se", p_sentence, 2, 0, REST),
    PRIM("word", p_word, 2, 0, REST),
    PRIM("count", p_count, 1, 1, 1),
    DAT2("item", p_item, 2, 2, 2),
    PRIM("firsts", p_firsts, 1, 1, 1),
    PRIM("butfirsts", p_butfirsts, 1, 1, 1),
    PRIM("bfs", p_butfirsts, 1, 1, 1),
    PRIM("memberp", p_memberp, 2, 2, 2),
    PRIM("member?", p_memberp, 2, 2, 2),
    PRIM("member", p_member, 2, 2, 2),
    PRIM("substringp", p_substringp, 2, 2, 2),
    PRIM("substring?", p_substringp, 2, 2, 2),
    PRIM("beforep", p_beforep, 2, 2, 2),
    PRIM("before?", p_beforep, 2, 2, 2),
    PRIM("ascii", p_ascii, 1, 1, 1),
    PRIM("char", p_char, 1, 1, 1),
    PRIM("uppercase", p_uppercase, 1, 1, 1),
    PRIM("lowercase", p_lowercase, 1, 1, 1),
    PRIM("reverse", p_reverse, 1, 1, 1),
    PRIM("gensym", p_gensym, 0, 0, 0),
    PRIM("quoted", p_quoted, 1, 1, 1),

    /* property lists */
    PRIM("pprop", p_pprop, 3, 3, 3),
    PRIM("gprop", p_gprop, 2, 2, 2),
    PRIM("remprop", p_remprop, 2, 2, 2),
    PRIM("plist", p_plist, 1, 1, 1),
    PRIM("plistp", p_plistp, 1, 1, 1),
    PRIM("plist?", p_plistp, 1, 1, 1),

    /* arrays and mutators */
    DAT2("array", p_array, 1, 1, 2),
    DAT2("mdarray", p_mdarray, 1, 1, 2),
    DAT2("listtoarray", p_listtoarray, 1, 1, 2),
    DAT2("arraytolist", p_arraytolist, 1, 1, 1),
    DAT2("arrayp", p_arrayp, 1, 1, 1),
    DAT2("array?", p_arrayp, 1, 1, 1),
    DAT2("setitem", p_setitem, 3, 3, 3),
    DAT2(".setitem", p_dotsetitem, 3, 3, 3),
    DAT2("mditem", p_mditem, 2, 2, 2),
    DAT2("mdsetitem", p_mdsetitem, 3, 3, 3),
    DAT2(".eq", p_doteq, 2, 2, 2),
    DAT2(".setfirst", p_dotsetfirst, 2, 2, 2),
    DAT2(".setbf", p_dotsetbf, 2, 2, 2),

    /* input */
    REPL("readlist", p_readlist, 0, 0, 0),
    REPL("rl", p_readlist, 0, 0, 0),
    REPL("readword", p_readword, 0, 0, 0),
    REPL("rw", p_readword, 0, 0, 0),
    REPL("error", p_error, 0, 0, 0),
    REPL("readchar", p_readchar, 0, 0, 0),
    REPL("rc", p_readchar, 0, 0, 0),
    REPL("readchars", p_readchars, 1, 1, 1),
    REPL("rcs", p_readchars, 1, 1, 1),
    REPL("keyp", p_keyp, 0, 0, 0),
    REPL("key?", p_keyp, 0, 0, 0),

    /* output */
    PRIM("print", p_print, 1, 0, REST),
    PRIM("pr", p_print, 1, 0, REST),
    PRIM("type", p_type, 1, 0, REST),
    PRIM("show", p_show, 1, 0, REST),

    /* variables */
    PRIM("make", p_make, 2, 2, 2),
    PRIM("thing", p_thing, 1, 1, 1),
    PRIM("localmake", p_localmake, 2, 2, 2),
    PRIM("name", p_name, 2, 2, 2),
    PRIM("ignore", p_ignore, 1, 1, 1),
    PRIM("local", p_local, 1, 1, REST),
    PRIM("namep", p_namep, 1, 1, 1),
    PRIM("name?", p_namep, 1, 1, 1),

    /* control */
    CTRL("run", CTL_RUN, 1, 1, 1),
    CTRL("if", CTL_IF, 2, 2, 3),
    CTRL("ifelse", CTL_IFELSE, 3, 3, 3),
    CTRL("repeat", CTL_REPEAT, 2, 2, 2),
    CTRL("forever", CTL_REPEAT, 1, 1, 1),   /* REPEAT with one input */
    /* IF with one input; eval.c tells them apart by the third letter */
    CTRL("iftrue", CTL_IF, 1, 1, 1),
    CTRL("ift", CTL_IF, 1, 1, 1),
    CTRL("iffalse", CTL_IF, 1, 1, 1),
    CTRL("iff", CTL_IF, 1, 1, 1),
    CTL9("test", p_test, 1, 1, 1),
    CTRL("stop", CTL_STOP, 0, 0, 0),
    CTRL("output", CTL_OUTPUT, 1, 1, 1),
    CTRL("op", CTL_OUTPUT, 1, 1, 1),
    CTRL("apply", CTL_APPLY, 2, 2, 2),
    CTRL("invoke", CTL_INVOKE, 2, 1, REST),
    CTRL("for", CTL_FOR, 2, 2, 2),
    CTRL("foreach", CTL_FOREACH, 2, 2, REST),
    CTRL("while", CTL_WHILE, 2, 2, 2),
    CTRL("until", CTL_UNTIL, 2, 2, 2),
    CTRL("do.while", CTL_DOWHILE, 2, 2, 2),
    CTRL("do.until", CTL_DOUNTIL, 2, 2, 2),
    CTRL("catch", CTL_CATCH, 2, 2, 2),
    CTRL("throw", CTL_CATCH, 1, 1, 2),
    PRIM("repcount", p_repcount, 0, 0, 0),
    SND("wait", p_wait, 1, 1, 1),
    SND("tone", p_tone, 2, 2, 2),
    SND("bgtone", p_bgtone, 2, 2, 2),
    SND("quiet", p_quiet, 0, 0, 0),
    SND("soundp", p_soundp, 0, 0, 0),
    SND("sound?", p_soundp, 0, 0, 0),
    SND("play", p_play, 1, 1, 1),
    SND("instrument", p_instrument, 1, 1, 1),
    PRIM("bye", p_bye, 0, 0, 0),
    PRIM("more", p_more, 0, 0, 0),

    /* turtle graphics */
    TURT("forward", p_forward, 1, 1, 1),
    TURT("fd", p_forward, 1, 1, 1),
    TURT("back", p_back, 1, 1, 1),
    TURT("bk", p_back, 1, 1, 1),
    TURT("left", p_left, 1, 1, 1),
    TURT("lt", p_left, 1, 1, 1),
    TURT("right", p_right, 1, 1, 1),
    TURT("rt", p_right, 1, 1, 1),
    TURT("home", p_home, 0, 0, 0),
    TURT("setxy", p_setxy, 2, 2, 2),
    TURT("setx", p_setx, 1, 1, 1),
    TURT("sety", p_sety, 1, 1, 1),
    TURT("setpos", p_setpos, 1, 1, 1),
    TURT("setheading", p_setheading, 1, 1, 1),
    TURT("seth", p_setheading, 1, 1, 1),
    TURT("xcor", p_xcor, 0, 0, 0),
    TURT("ycor", p_ycor, 0, 0, 0),
    TURT("pos", p_pos, 0, 0, 0),
    G2("fill", p_fill, 0, 0, 0),
    G2("label", p_label, 1, 1, 1),
    G2(".polystart", p_polystart, 0, 0, 0),
    G2(".polyend", p_polyend, 1, 1, 1),
    G2("mousepos", p_mousepos, 0, 0, 0),
    G2("clickpos", p_clickpos, 0, 0, 0),
    G2("buttonp", p_buttonp, 0, 0, 0),
    G2("button?", p_buttonp, 0, 0, 0),
    G2("button", p_button, 0, 0, 0),
    G2("joystick", p_joystick, 1, 1, 1),
    G2("joystickp", p_joystickp, 1, 1, 1),
    G2("joystick?", p_joystickp, 1, 1, 1),
    TURT("heading", p_heading, 0, 0, 0),
    TURT("clearscreen", p_clearscreen, 0, 0, 0),
    TURT("cs", p_clearscreen, 0, 0, 0),
    TURT("clean", p_clean, 0, 0, 0),
    TURT("penup", p_penup, 0, 0, 0),
    TURT("pu", p_penup, 0, 0, 0),
    TURT("pendown", p_pendown, 0, 0, 0),
    TURT("pd", p_pendown, 0, 0, 0),
    TURT("pendownp", p_pendownp, 0, 0, 0),
    TURT("pendown?", p_pendownp, 0, 0, 0),
    TURT("setpencolor", p_setpencolor, 1, 1, 1),
    TURT("setpc", p_setpencolor, 1, 1, 1),
    TURT("pencolor", p_pencolor, 0, 0, 0),
    TURT("pc", p_pencolor, 0, 0, 0),
    TURT("showturtle", p_showturtle, 0, 0, 0),
    TURT("st", p_showturtle, 0, 0, 0),
    TURT("hideturtle", p_hideturtle, 0, 0, 0),
    TURT("ht", p_hideturtle, 0, 0, 0),
    TURT("shownp", p_shownp, 0, 0, 0),
    TURT("shown?", p_shownp, 0, 0, 0),
    TURT("wrap", p_wrap, 0, 0, 0),
    TURT("window", p_window, 0, 0, 0),
    TURT("fence", p_fence, 0, 0, 0),
    TURT("textscreen", p_textscreen, 0, 0, 0),
    TURT("ts", p_textscreen, 0, 0, 0),
    TURT("splitscreen", p_splitscreen, 0, 0, 0),
    TURT("ss", p_splitscreen, 0, 0, 0),
    TURT("fullscreen", p_fullscreen, 0, 0, 0),
    TURT("fs", p_fullscreen, 0, 0, 0),

    /* workspace */
    LOOP("bury", p_bury, 1, 1, 1),
    LOOP("unbury", p_unbury, 1, 1, 1),
    LOOP("buriedp", p_buriedp, 1, 1, 1),

    /* the workspace (listing.c, bank 12) */
    WSP("procedures", p_procedures, 0, 0, 0),
    WSP("primitives", p_primitives, 0, 0, 0),
    WSP("names", p_names, 0, 0, 0),
    WSP("plists", p_plists, 0, 0, 0),
    WSP("contents", p_contents, 0, 0, 0),
    WSP("procedurep", p_procedurep, 1, 1, 1),
    WSP("procedure?", p_procedurep, 1, 1, 1),
    WSP("primitivep", p_primitivep, 1, 1, 1),
    WSP("primitive?", p_primitivep, 1, 1, 1),
    WSP("definedp", p_definedp, 1, 1, 1),
    WSP("defined?", p_definedp, 1, 1, 1),
    WSP("text", p_text, 1, 1, 1),
    DAT2("define", p_define, 2, 2, 2),
    DAT2("copydef", p_copydef, 2, 2, 2),
    WSP("po", p_po, 1, 1, 1),
    WSP("printout", p_po, 1, 1, 1),
    WSP("pot", p_pot, 1, 1, 1),
    WSP("poall", p_poall, 0, 0, 0),
    WSP("pops", p_pops, 0, 0, 0),
    WSP("pons", p_pons, 0, 0, 0),
    WSP("popls", p_popls, 0, 0, 0),
    WSP("pots", p_pots, 0, 0, 0),
    WSP("erase", p_erase, 1, 1, 1),
    WSP("er", p_erase, 1, 1, 1),
    WSP("erall", p_erall, 0, 0, 0),
    WSP("erps", p_erps, 0, 0, 0),
    WSP("erns", p_erns, 0, 0, 0),
    WSP("erpls", p_erpls, 0, 0, 0),
    WSP("ern", p_ern, 1, 1, 1),
    WSP("erpl", p_erpl, 1, 1, 1),
    WSP("save", p_save, 1, 1, 2),
    WSP("files", p_files, 0, 0, 1),
    WSP("dirs", p_dirs, 0, 0, 1),
    WSP("dir", p_dir, 0, 0, 1),
    REPL(".load", p_dotload, 1, 1, 2),   /* LOAD is lib/LOGOLIB/LOAD.LG */
    REPL(".edit", p_dotedit, 1, 1, 1),   /* EDIT, ED, EDALL ...: lib/LOGOLIB */

    /* streams (streams.c, bank 10) */
    B10("openread", p_openread, 1, 1, 1),
    B10("openwrite", p_openwrite, 1, 1, 1),
    B10("openappend", p_openappend, 1, 1, 1),
    B10("close", p_close, 1, 1, 1),
    B10("closeall", p_closeall, 0, 0, 0),
    B10("setread", p_setread, 1, 1, 1),
    B10("setwrite", p_setwrite, 1, 1, 1),
    B10("reader", p_reader, 0, 0, 0),
    B10("writer", p_writer, 0, 0, 0),
    B10("allopen", p_allopen, 0, 0, 0),
    B10("eofp", p_eofp, 0, 0, 0),
    B10("eof?", p_eofp, 0, 0, 0),
    LOOP("buried?", p_buriedp, 1, 1, 1),
    PRIM("recycle", p_recycle, 0, 0, 0),
    PRIM("nodes", p_nodes, 0, 0, 0),
};

const uint16_t nprims = sizeof prims / sizeof prims[0];

void prims_init(void)
{
    for (uint16_t i = 0; i < nprims; ++i) {
        obj b = word_bind(intern_cstr(prims[i].name));
        node_set_b(b, mkfix(i));
    }
}

/* ---- helpers --------------------------------------------------------- */

/* default, minimum and maximum inputs of a primitive or procedure (for
   PF_VAR procedures from vinfo, see proc_define_impl in parse.c) */
void procref_arity(obj p, uint8_t *dflt, uint8_t *min, uint8_t *max)
{
    if (IS_FIX(p)) {
        const struct prim *pr = &prims[fixval(p)];
        *dflt = pr->dflt;
        *min = pr->min;
        *max = pr->max;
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

int32_t arg_int(uint8_t i)
{
    num n;
    int32_t v;
    if (!num_of(pargs[i], &n) || !num_to_int(&n, &v))
        err_bad_input(pargs[i]);
    return v;
}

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

char *file_name_arg(uint8_t i)
{
    obj x = pargs[i];
    if (!is_word(x))
        err_bad_input(x);
    uint8_t n = word_text(x, txt_b);
    if (n == 0 || n > HAL_NAME_MAX)
        err_bad_input(x);
    return txt_b;
}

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
