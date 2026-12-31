/* prims.h — the primitive procedure table. */
#ifndef PRIMS_H
#define PRIMS_H

#include "core/obj.h"
#include "hal/hal.h"

#define ARGS_MAX 32
#define REST 255   /* max inputs: unlimited */

/* Control primitives are run by the evaluator itself. */
enum {
    CTL_NONE, CTL_RUN, CTL_IF, CTL_IFELSE, CTL_REPEAT, CTL_STOP, CTL_OUTPUT,
    CTL_APPLY, CTL_INVOKE,
    CTL_FOR, CTL_FOREACH,
    CTL_WHILE,  /* WHILE UNTIL DO.WHILE DO.UNTIL (told apart by name, loops.c) */
    CTL_CATCH,  /* CATCH and THROW (told apart by their default inputs) */
    CTL_ASK,    /* ASK and EACH (told apart by their number of inputs) */
    CTL_WAIT,   /* WAIT: a loop of frames in the machine, so WHEN handlers
                   run between them (Step 9d) */
    CTL_PAUSE   /* PAUSE, and CONTINUE (bank byte 1): core/debug.c */
    /* no room for more: ctl is 4 bits */
};

/* Loops (prims/loops.c, bank 8, through resident wrappers in far.c):
   what the evaluator does next, with loop_arg */
enum {
    LA_DONE,   /* the loop has finished; its value is loop_arg
                  (NOVALUE, except for ASK)                       */
    LA_BODY,   /* run instruction trees loop_arg                */
    LA_EXPR,   /* evaluate trees loop_arg, give the value back  */
    LA_CALL    /* run procref loop_arg on pargs                 */
};
extern obj loop_arg;

/* IF IFELSE AND OR NOT TEST whose condition is a list (prims/cond.c,
   bank 18): cond_start from the evaluator, cond_step from loop_step in
   these two phases (after loops.c's own) */
#define PH_LOGIC    20
#define PH_LOGIC_IF 21
uint8_t cond_start(void);
uint8_t cond_step(obj v);
obj case_cond(void);   /* CASE COND: the instructions RUN is to run */
/* CASCADE (prims/cascade.c, bank 19): loops.c starts it in PH_CASCADE
   and passes it the values in these phases; LA_CALL: call template
   loop_arg on pargs */
#define PH_CASCADE    22
#define PH_CASC_ROUND 23
#define PH_CASC_TEST  24
#define PH_CASC_FINAL 25
uint8_t cascade_step(obj v);
/* a value v left over in an instruction list (misc.c, far.c): "You
   don't say what to do with v", or with .IMPLIEDSHOW on, in the line
   typed at the prompt, shown */
void dont_say(obj v);
uint8_t loop_start(uint8_t ctl);   /* push the frame for loop ctl on pargs */
uint8_t loop_step(obj v);          /* v: value of the work just done */
/* MAP MAP.SE FILTER FIND REDUCE, FOREACH's variants (prims/hof.c, bank
   18, through far.c): what hof does at each point of FOREACH's loop */
enum { HOF_START, HOF_CALL, HOF_TAKE, HOF_FINISH };
obj hof(uint8_t op, obj v);

/* APPLY / INVOKE templates (prims/template.c, bank 8, entered through
   the resident wrapper template_setup). The cache is marked by the GC
   (eval.c). */
#define TMPL_CACHE 8   /* power of two */
extern obj tmpl_cache[2 * TMPL_CACHE];
extern uint8_t tmpl_cache_n[TMPL_CACHE];
obj template_setup(bool is_apply);   /* procref to run on pargs */

typedef obj (*prim_fn)(void);   /* inputs in pargs[0..pargc-1] */

/* What a call needs, resident (table.c). The name and the minimum and
   maximum inputs are in prim_infos (names.c, bank BANK_NAMES): 4 bytes
   a primitive of resident RAM instead of 8. */
struct prim {
    prim_fn fn;
    uint8_t dflt;       /* default number of inputs */
    uint8_t ctl : 4;    /* CTL_* */
    uint8_t bank : 4;   /* code bank holding fn (see core/bank.h) */
};
#if defined(HAL_X16)
/* 4 bytes, so indexing the table is a shift (the evaluator does it per call) */
_Static_assert(sizeof(struct prim) == 4, "struct prim should be 4 bytes");
#endif
struct prim_info {
    uint16_t name;      /* offset in prim_names (names.h) */
    uint8_t min, max;
};

/* call a primitive's function in its code bank (far.c) */
obj prim_call(const struct prim *p);

/* Indexes the parser and evaluator refer to directly. */
enum {
    P_SUM, P_DIFFERENCE, P_PRODUCT, P_QUOTIENT, P_MINUS,
    P_EQUALP, P_NOTEQUALP, P_LESSP, P_GREATERP, P_LESSEQUALP, P_GREATEREQUALP,
    P__FIRST_GENERAL,
    P_ARRAYLIT = P__FIRST_GENERAL,  /* "{": a fresh copy of an array literal */
    P_UNKNOWN,                      /* "{unknown": "I don't know how to" */
    P_CONTINUE, P_CO                /* may end a line without its input */
};
obj p_unknown(void);

extern struct prim prims[];   /* not const: module.c points a left-out module's entries elsewhere */
extern const uint16_t nprims;
/* primitive i's name, in a resident buffer the next call reuses (table.c) */
const char *prim_name(uint16_t i);

/* evaluator registers shared with primitives */
extern obj pargs[ARGS_MAX];
extern uint8_t pargc;
extern uint16_t cur_prim;
extern uint8_t cur_infix;   /* eval.c: cur_prim was written as an operator */

void prims_init(void);   /* bind primitive names */

/* helpers for primitive implementations */
obj     truth_obj(bool b);
bool    arg_truth(uint8_t i);
int32_t whole_of(obj x);   /* a whole number, else an error naming x */
int32_t arg_int(uint8_t i);
uint8_t arg_text(uint8_t i, char *buf);    /* word or number as text */
/* input i as a file name (a word of 1..HAL_NAME_MAX characters), in
   txt_b: use it at once (to open the file, or in an error message) */
char   *file_name_arg(uint8_t i);
void    prefix_apply(char *name);
bool    fixed_primitive(obj bind);   /* bind holds a primitive TO may not replace (redef.c) */   /* SETPREFIX's folder (core/repl.c) */
obj prefix_op(uint8_t op);   /* resident (far.c): into BANK_PREFIX */
obj p_setprefix(void);
obj p_prefix(void);
/* LOAD's and SAVE's optional input: true for the word QUIET, false if
   there is none (or it is []); anything else is an error */
bool    quiet_arg(uint8_t i);
/* x as PRINT shows it (a list without its brackets) into buf (at least
   256 bytes), NUL-ended; its length (LABEL) */
uint8_t print_text(obj x, char *buf);
obj     arg_list(uint8_t i);

/* Text buffers shared by the bank-3 primitives (host: defined in data.c;
   X16: golden RAM, shared with PLAY). A
   banked file's variables live in resident RAM, so sharing two buffers
   instead of one or two per file saves low RAM. logo_equal uses both. */
#if defined(HAL_X16)
/* in golden RAM (core/memmap.h), to keep resident RAM for the C stack */
#include "core/memmap.h"
#define txt_a ((char *)TXT_A)
#define txt_b ((char *)TXT_B)
#else
extern char txt_a[256], txt_b[256];
#endif
bool logo_equal(obj a, obj b);
bool case_fold(void);   /* CASEIGNOREDP isn't FALSE; bank 3 only */   /* EQUALP's test; bank 3 only */
obj  first_of(obj x);            /* FIRST of x; bank 3 only */
obj  butfirst_of(obj x);         /* BUTFIRST of x; bank 3 only */

/* implementations, grouped by file */
obj p_sum(void);
obj p_difference(void);
obj p_product(void);
obj p_quotient(void);
obj p_remainder(void);
obj p_modulo(void);
obj p_minus(void);
obj p_abs(void);
obj p_int(void);
obj p_round(void);
obj p_sqrt(void);
obj p_power(void);
obj p_random(void);
obj p_sin(void);
obj p_cos(void);
obj p_arctan(void);
obj p_radsin(void);
obj p_radcos(void);
obj p_radarctan(void);
obj p_exp(void);
obj p_ln(void);
obj p_log10(void);
obj p_form(void);

obj p_equalp(void);
obj p_notequalp(void);
obj p_lessp(void);
obj p_greaterp(void);
obj p_lessequalp(void);
obj p_greaterequalp(void);
obj p_numberp(void);
obj p_wordp(void);
obj p_listp(void);
obj p_emptyp(void);

obj p_first(void);
obj p_butfirst(void);
obj p_last(void);
obj p_butlast(void);
obj p_fput(void);
obj p_lput(void);
obj p_list(void);
obj p_sentence(void);
obj p_word(void);
obj p_count(void);
obj p_item(void);

obj p_memberp(void);
obj p_member(void);
obj p_beforep(void);
obj p_substringp(void);
obj p_ascii(void);
obj p_vbarredp(void);
obj p_trace(void);
obj p_untrace(void);
obj p_step(void);
obj p_unstep(void);
obj p_tracedp(void);
obj p_steppedp(void);
obj p_char(void);
obj p_hex(void);
obj p_bin(void);
obj p_uppercase(void);
obj p_lowercase(void);
obj p_reverse(void);
obj p_gensym(void);
obj p_quoted(void);

obj p_pprop(void);
obj p_gprop(void);
obj p_remprop(void);
obj p_plist(void);
obj p_plistp(void);

obj p_array(void);
obj p_mdarray(void);
obj p_listtoarray(void);
obj p_arraytolist(void);
obj p_arraylit(void);
obj p_arrayp(void);
obj p_setitem(void);
obj p_dotsetitem(void);
obj p_mditem(void);
obj p_mdsetitem(void);
obj p_doteq(void);
obj p_dotsetfirst(void);
obj p_dotsetbf(void);
obj p_impliedshow(void);
obj p_firsts(void);
obj p_butfirsts(void);

obj p_print(void);
obj p_type(void);
obj p_show(void);

obj p_make(void);
obj p_thing(void);
obj p_localmake(void);
obj p_name(void);
obj p_ignore(void);
obj p_local(void);
obj p_namep(void);
obj p_repcount(void);

obj p_forward(void);
obj p_back(void);
obj p_left(void);
obj p_right(void);
obj p_home(void);
obj p_setxy(void);
obj p_setx(void);
obj p_sety(void);
obj p_setpos(void);
obj p_setheading(void);
obj p_xcor(void);
obj p_ycor(void);
obj p_pos(void);
obj p_heading(void);
obj p_clearscreen(void);
obj p_clean(void);
obj p_penup(void);
obj p_pendown(void);
obj p_pendownp(void);
obj p_setpencolor(void);
obj p_pencolor(void);
obj p_showturtle(void);
obj p_hideturtle(void);
obj p_shownp(void);
obj p_wrap(void);
obj p_window(void);
obj p_fence(void);
obj p_textscreen(void);
obj p_splitscreen(void);
obj p_fullscreen(void);
obj p_screenmode(void);

obj p_readlist(void);
obj p_readword(void);
obj p_forth(void);   /* src/forth/lforth.c (make LOGO_FORTH=1) */
obj p_forthdefine(void);
obj p_forthcall(void);
obj p_forthxt(void);
obj p_forthload(void);
obj p_fortharray(void);
obj p_forthfree(void);
obj p_readrawline(void);
obj p_parse(void);
obj p_runparse(void);
obj p_erasefile(void);
obj p_dribble(void);
obj p_fulltext(void);
obj p_setscrunch(void);
obj p_scrunch(void);
obj p_nodribble(void);
obj p_error(void);
obj p_readchar(void);
obj p_readchars(void);
obj p_keyp(void);
obj p_bury(void);
obj p_unbury(void);
obj p_buriedp(void);

obj p_tone(void);
obj p_more(void);   /* misc.c */
/* listing.c (bank 12) */
obj p_procedures(void);
obj p_primitives(void);
obj p_names(void);
obj p_plists(void);
obj p_contents(void);
obj p_procedurep(void);
obj p_setspeed(void);
obj p_timer(void);
obj p_towards(void);
obj p_distance(void);
obj p_when(void);
obj p_whens(void);
obj p_clearwhens(void);
obj p_loadmodule(void);   /* core/modstub.c */
obj p_unloadmodule(void);
obj p_modules(void);
obj p_deftile(void);
obj p_settile(void);
obj p_tile(void);
obj p_cleartiles(void);
obj p_resettimer(void);
obj p_speed(void);
obj p_setvelocity(void);
obj p_velocity(void);
obj p_settrail(void);
obj p_preparse(void);
obj p_primitivep(void);
obj p_definedp(void);
obj p_text(void);
obj p_define(void);
obj p_tag(void);
obj p_defmacro(void);
obj p_macrop(void);
obj p_copydef(void);
obj p_po(void);
obj p_pot(void);
obj p_poall(void);
obj p_pops(void);
obj p_pons(void);
obj p_popls(void);
obj p_pots(void);
obj p_erase(void);
obj p_erall(void);
obj p_erps(void);
obj p_erns(void);
obj p_erpls(void);
obj p_ern(void);
obj p_erpl(void);
obj p_save(void);
obj p_dotsave(void);
obj p_files(void);
obj p_dirs(void);
obj p_dir(void);
obj p_dotload(void);   /* repl.c */
obj p_dotedit(void);   /* repl.c; EDIT is lib/LOGOLIB/EDIT.LG */
obj p_edtext(void);    /* edhook.c */
obj p_edlines(void);
extern obj ed_last;
extern obj ed_fname;      /* EDITFILE's file, a string (repl.c) */
extern obj prefix_word;   /* SETPREFIX's folder, or NIL (prefix.c) */
extern uint8_t prefix_len;   /* its length */
/* streams.c (bank 10) */
extern obj stream_name[HAL_FILES];   /* GC roots, marked in eval.c */
extern obj stream_path[HAL_FILES];   /* (streams.c) */
obj name_string(const char *s);      /* a NUL-ended file name as a string (core/fname.c) */
extern int8_t stream_reader;         /* SETREAD's file, -1: keyboard */
obj p_openread(void);
obj p_openwrite(void);
obj p_openappend(void);
obj p_openupdate(void);
obj p_readpos(void);
obj p_writepos(void);
obj p_setreadpos(void);
obj p_setwritepos(void);
obj p_close(void);
obj p_closeall(void);
obj p_room(void);
obj p_setread(void);
obj p_setwrite(void);
obj p_reader(void);
obj p_writer(void);
obj p_allopen(void);
obj p_eofp(void);

obj p_bgtone(void);
obj p_quiet(void);
obj p_soundp(void);
obj p_fill(void);
obj p_mousepos(void);
obj p_clickpos(void);
obj p_buttonp(void);
obj p_button(void);
obj p_tell(void);
obj p_setres(void);
obj p_cleartext(void);
obj p_cursor(void);
obj p_setcursor(void);
obj p_buried(void);
obj p_hires(void);
obj p_lores(void);
obj p_res(void);
obj p_setsplit(void);
obj p_lasterror(void);
obj p_sethirescolors(void);
obj p_setdither(void);
obj p_line(void);
obj p_setpixel(void);
obj p_pixel(void);
obj p_fillat(void);
obj p_setsh(void);
obj p_shape(void);
obj p_putsh(void);
obj p_getsh(void);
obj p_who(void);
obj p_joystick(void);
obj p_joystickp(void);
obj p_polystart(void);
obj p_polyend(void);
obj p_label(void);
obj p_play(void);
obj p_instrument(void);
obj p_bgplay(void);
obj p_setwave(void);
obj p_setpulse(void);
obj p_setvolume(void);
obj p_setpan(void);
obj p_setenvelope(void);
obj p_note(void);
obj p_setinstrument(void);
obj p_pattern(void);
obj p_playsong(void);
obj p_loopsong(void);
obj p_stopsong(void);
obj p_songp(void);
obj p_settempo(void);
obj p_mute(void);
obj p_unmute(void);
obj p_nextpattern(void);
obj p_erasepattern(void);
obj p_erasepatterns(void);
obj p_currentpattern(void);
obj p_beatnumber(void);
obj p_fade(void);
obj p_setwobble(void);
obj p_setvibrato(void);
obj p_settremolo(void);
obj p_setdrum(void);
obj p_noteon(void);
obj p_noteoff(void);
obj p_voicep(void);
obj p_dotvoicelevel(void);
obj p_bye(void);
obj p_recycle(void);
obj p_nodes(void);
obj p_gc(void);
obj p_arity(void);
obj p_bitand(void);
obj p_bitor(void);
obj p_bitxor(void);
obj p_bitnot(void);
obj p_ashift(void);
obj p_lshift(void);
obj p_rerandom(void);
obj p_penpaint(void);
obj p_penerase(void);
obj p_penreverse(void);
obj p_penmode(void);
obj p_setbackground(void);
obj p_background(void);
obj p_setpalette(void);
obj p_palette(void);

#endif
