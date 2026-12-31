/*
 * far.c — resident entry points into banked code (see bank.h).
 * Each wrapper maps in the callee's bank, calls it, and restores the
 * caller's bank. They must stay out of line so they remain resident.
 */
#include "core/bank.h"
#include "core/eval.h"
#include "core/evalint.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/parse.h"
#include "core/printer.h"
#include "core/reader.h"
#include "core/repl.h"
#include "prims/prims.h"
#include "services/turtle.h"
#include "services/motion.h"
#include "services/editor.h"
#include "services/tiles.h"
#include "core/module.h"

obj  treeify_list_impl(obj list);
obj  proc_cache_impl(obj proc);
void repl_run_impl(void);

__attribute__((noinline)) obj treeify_list(obj list)
{
    PROF(treeify);
    return FAR(BANK_FRONT, treeify_list_impl(list));
}

FAR_STUB(obj, proc_cache, (obj proc), (proc), BANK_FRONT, proc_cache_impl)

FARV_STUB(repl_run, (void), (), BANK_REPL, repl_run_impl)

void prefix_apply_impl(char *name);
FARV_STUB(prefix_apply, (char *name), (name), BANK_PREFIX, prefix_apply_impl)
FAR_STUB(obj, prefix_op, (uint8_t op), (op), BANK_PREFIX, prefix_dispatch)

/* front end (bank 1) entry points used by the REPL (bank 7) */
int8_t reader_parse_impl(const char *s, uint16_t len, bool more, obj *out);
void   proc_define_impl(obj name, obj formals, obj lines, uint8_t pf);
FAR_STUB(int8_t, reader_parse, (const char *s, uint16_t len, bool more, obj *out), (s, len, more, out), BANK_FRONT, reader_parse_impl)
FARV_STUB(proc_define, (obj name, obj formals, obj lines, uint8_t pf), (name, formals, lines, pf), BANK_DEFINE, proc_define_impl)

void turtle_start_impl(void);
void turtles_init_impl(void);
__attribute__((noinline)) void turtle_start(void)
{
    FARV(BANK_TURTLE, turtle_start_impl());
    FARV(BANK_TURTLES, turtles_init_impl());
}

void turtles_set_impl(obj x, bool show);
FARV_STUB(turtles_set, (obj x, bool show), (x, show), BANK_TURTLES, turtles_set_impl)
obj p_who(void);
FAR_STUB(obj, turtles_who, (void), (), BANK_TURTLES, p_who)

/* the turtle-free drawing commands (prims/draw.c, bank 14) reach the
   pixel reader and FILL's flood (bank 13) through these */
FAR_STUB(uint8_t, gfx_read_far, (int16_t x, int16_t y), (x, y), BANK_GRAPHICS2, gfx_read)
void fill_at_impl(int16_t x, int16_t y, uint8_t pen);
FARV_STUB(fill_at, (int16_t x, int16_t y, uint8_t pen), (x, y, pen), BANK_GRAPHICS2, fill_at_impl)

uint8_t shape_arg_impl(obj x);
FAR_STUB(uint8_t, shape_arg, (obj x), (x), BANK_TURTLES, shape_arg_impl)
obj shape_obj_impl(uint8_t s);
FAR_STUB(obj, shape_obj, (uint8_t s), (s), BANK_TURTLES, shape_obj_impl)

/* x16-kit/turtle's (its bank: src/turtle_config.h) */
FARV_STUB(turtle_resize, (void), (), BANK_TURTLE, turtle_screen_size)

/* turtles that move by themselves (services/motion.h) */
void motion_set_impl(uint8_t i, fix16 vx, fix16 vy, bool follow);
__attribute__((noinline)) void motion_set(uint8_t i, fix16 vx, fix16 vy, bool follow)
{
    if (!(mod_out & MOD_GAMES))
        FARV(BANK_MOTION, motion_set_impl(i, vx, vy, follow));
}
void motion_screen_impl(void);
/* the motion wrappers do nothing when the games module is left out
   (core/module.h): its bank may be the heap's */
__attribute__((noinline)) void motion_screen(void)
{
    if (!(mod_out & MOD_GAMES))
        FARV(BANK_MOTION, motion_screen_impl());
}
void motion_stop_all_impl(void);
__attribute__((noinline)) void motion_stop_all(void)
{
    if (!(mod_out & MOD_GAMES))
        FARV(BANK_MOTION, motion_stop_all_impl());
}
void motion_drain_impl(void);
__attribute__((noinline)) void motion_drain(void)
{
    if (!(mod_out & MOD_GAMES))
        FARV(BANK_MOTION, motion_drain_impl());
}
/* a C wrapper, not a FAR_STUB: link-time optimisation passes its
   constant inputs on into the target, which a stub would stop */
__attribute__((noinline)) void turtle_aim(fix16 s)
{
    FARV(BANK_TURTLE, turtle_aim_xy(s));   /* x16-kit/turtle's */
}
FARV_STUB(turtle_trail, (int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c), (x0, y0, x1, y1, c), BANK_LINES, turtle_trail_line)
void tiles_redraw_impl(void);
__attribute__((noinline)) void tiles_redraw(void)
{
    if (!(mod_out & MOD_GAMES))
        FARV(BANK_TILES, tiles_redraw_impl());
}
/* the tile primitives (tiles.c), from their stubs in BANK_WHEN (when.c) */
FAR_STUB(obj, tiles_op, (uint8_t op), (op), BANK_TILES, tiles_dispatch)
bool when_poll_impl(uint8_t how);
FAR_STUB(bool, when_poll, (uint8_t how), (how), BANK_WHEN, when_poll_impl)
obj when_take_impl(void);
FAR_STUB(obj, when_take, (void), (), BANK_WHEN, when_take_impl)
void turtle_motion_push_impl(bool force);
FARV_STUB(turtle_motion_push, (bool force), (force), BANK_TURTLE, turtle_motion_push_impl)
FARV_STUB(turtle_line, (int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c,
                                           uint8_t how), (x0, y0, x1, y1, c, how), BANK_LINES, turtle_edge_line)

FARV_STUB(turtle_select, (uint8_t n), (n), BANK_TURTLES, turtle_swap_in)   /* x16-kit/turtle */

/* the first told turtle current, for code that uses "the" turtle
   (FILL, LABEL, FILLED) after a per-turtle primitive left another */
static __attribute__((noinline)) void turtle_first(void)
{
    if (turtle_num != told[0])
        turtle_select(told[0]);
}

/* arrays (prims/array.c): element access for the printer, and array
   literals for the reader */
obj array_item_impl(obj arr, uint16_t i);
obj list_to_array_impl(obj list, int16_t origin);
obj array_to_list_impl(obj arr);
FAR_STUB(obj, array_item, (obj arr, uint16_t i), (arr, i), BANK_DATA2, array_item_impl)
FAR_STUB(obj, list_to_array, (obj list, int16_t origin), (list, origin), BANK_DATA2, list_to_array_impl)
FAR_STUB(obj, array_to_list, (obj arr), (arr), BANK_DATA2, array_to_list_impl)

obj vararg_setup_impl(obj proc);
FAR_STUB(obj, vararg_setup, (obj proc), (proc), BANK_LOOPS, vararg_setup_impl)

/* the variables set at start-up (startvars.c) */
void start_vars_impl(void);
FARV_STUB(start_vars, (void), (), BANK_FILES2, start_vars_impl)

/* library autoload (repl.c): the procedure for word, or NIL */
obj autoload_impl(obj word);
FAR_STUB(obj, proc_autoload, (obj word), (word), BANK_REPL, autoload_impl)

/* numbers to and from text (numtext.c) */
bool    num_parse_impl(const char *s, uint8_t len, num *out);
uint8_t num_format_impl(const num *n, char *buf);
__attribute__((noinline)) bool num_parse(const char *s, uint8_t len, num *out)
{
    return FAR(BANK_CONTROL, num_parse_impl(s, len, out));
}
FAR_STUB(uint8_t, num_format, (const num *n, char *buf), (n, buf), BANK_CONTROL, num_format_impl)

void print_obj_impl(obj o, uint8_t how, putc_fn put);
FARV_STUB(print_obj, (obj o, uint8_t how, putc_fn put), (o, how, put), BANK_EXTRA, print_obj_impl)

uint8_t loop_start_impl(uint8_t ctl);
uint8_t loop_step_impl(obj v);
FAR_STUB(uint8_t, loop_start, (uint8_t ctl), (ctl), BANK_LOOPS, loop_start_impl)
__attribute__((noinline)) uint8_t loop_step(obj v) { return FAR(BANK_LOOPS, loop_step_impl(v)); }
uint8_t sort_step_impl(obj v);
obj hof_impl(uint8_t op, obj v);
__attribute__((noinline)) obj hof(uint8_t op, obj v) { return FAR(BANK_SORT, hof_impl(op, v)); }
FAR_STUB(uint8_t, sort_step, (obj v), (v), BANK_SORT, sort_step_impl)
uint8_t cond_start_impl(void);
uint8_t cond_step_impl(obj v);
FAR_STUB(uint8_t, cond_start, (void), (), BANK_SORT, cond_start_impl)
FAR_STUB(uint8_t, cond_step, (obj v), (v), BANK_SORT, cond_step_impl)
obj parse_impl(bool run);
__attribute__((noinline)) obj p_parse(void) { return FAR(BANK_FRONT, parse_impl(false)); }
__attribute__((noinline)) obj p_runparse(void) { return FAR(BANK_FRONT, parse_impl(true)); }

/* bank 20 (BANK_EXTRA) primitives: the table can't name the bank */
obj fulltext_impl(void);
obj arity_impl(void);
FAR_STUB(obj, p_fulltext, (void), (), BANK_EXTRA, fulltext_impl)
FAR_STUB(obj, p_arity, (void), (), BANK_EXTRA, arity_impl)
bool fixed_primitive_impl(obj bind);
FAR_STUB(bool, fixed_primitive, (obj bind), (bind), BANK_REDEF, fixed_primitive_impl)
obj case_cond_impl(void);
FAR_STUB(obj, case_cond, (void), (), BANK_SORT, case_cond_impl)
uint8_t cascade_step_impl(obj v);
FAR_STUB(uint8_t, cascade_step, (obj v), (v), BANK_CASCADE, cascade_step_impl)

/* the drum kit's names (prims/drums.c, bank 24), for PATTERN and SETDRUM */
uint8_t drum_of_impl(obj x);
uint16_t kit_step_impl(obj x);
uint16_t pitch_impl(obj x, uint8_t kind);
FAR_STUB(uint8_t, drum_of, (obj x), (x), BANK_DRUMS, drum_of_impl)
FAR_STUB(uint16_t, kit_step, (obj x), (x), BANK_DRUMS, kit_step_impl)
FAR_STUB(uint16_t, pitch_far, (obj x, uint8_t kind), (x, kind), BANK_DRUMS, pitch_impl)
obj repeat_next_slow_impl(obj oi, obj oc);
FAR_STUB(obj, repeat_next_slow, (obj oi, obj oc), (oi, oc), BANK_EVALSLOW, repeat_next_slow_impl)
void dont_say_impl(obj v);
FARV_STUB(dont_say, (obj v), (v), BANK_PRIMS, dont_say_impl)

/* CATCH, THROW, CATCH "ERROR, unwinding (core/unwind.c, bank 9) */
void catch_start_impl(void);
void unwind_to_impl(uint16_t limit);
bool throw_find_impl(void);
bool catch_error_impl(void);
bool catch_wanted_impl(void);
bool test_get_impl(void);   /* prims/control.c */
/* EDIT (repl.c p_dotedit): filling the text (listing.c, bank 12), the
   editor itself (services/editor.c, bank 11) */
void edit_fill_impl(obj x);
FARV_STUB(edit_fill, (obj x), (x), BANK_WORKSPACE, edit_fill_impl)
FAR_STUB(int, edit_op, (uint8_t op, char *p, uint16_t n), (op, p, n), BANK_FILES2, ed_op)
#if defined(HAL_X16)
extern uint8_t ed_parked;
__attribute__((noinline)) void edit_hide(void)
{
    ed_parked = 0;
    FARV(BANK_FILES2, ed_screen(false));
}
#endif

void turtle_outline_impl(uint16_t base, uint16_t n);
__attribute__((noinline)) void turtle_outline(uint16_t base, uint16_t n)
{
    turtle_first();
    FARV(BANK_LINES, turtle_outline_impl(base, n));
}

/* POWER (maths.c, bank 10): PRODUCT's checked multiply (arith.c) */
FAR_STUB(bool, num_mul_overflow_far, (int32_t a, int32_t b, int32_t *r), (a, b, r), BANK_ARITH, num_mul_overflow)

float atan2_impl(float y, float x);
FAR_STUB(float, maths_atan2, (float y, float x), (y, x), BANK_MATHS, atan2_impl)

/* long file names (core/fname.c, bank 24): hal.h file_path, and
   prims.h name_string */
uint8_t file_path_b(int8_t h, char *buf);
FAR_STUB(uint8_t, file_path, (int8_t h, char *buf), (h, buf), BANK_FNAME, file_path_b)
obj name_string_b(const char *s);
FAR_STUB(obj, name_string, (const char *s), (s), BANK_FNAME, name_string_b)

/* RT LT SETH (prims/graphics.c): an angle past +-TURTLE_LIMIT (prims/angle.c) */
bool angle_big_impl(obj a, fix16 *r);
__attribute__((noinline)) bool angle_big(obj a, fix16 *r) { return FAR(BANK_MORE, angle_big_impl(a, r)); }

/* TOWARDS, DISTANCE (prims/aim.c): turtle n's position (turtle.c) */
void turtle_pos_of_impl(uint8_t n, fix16 *x, fix16 *y);
FARV_STUB(turtle_pos_of, (uint8_t n, fix16 *x, fix16 *y), (n, x, y), BANK_TURTLE, turtle_pos_of_impl)

bool turtle_where_impl(int16_t *x, int16_t *y, uint8_t *pen);
__attribute__((noinline)) bool turtle_pixel(int16_t *x, int16_t *y, uint8_t *pen)
{
    turtle_first();
    return FAR(BANK_TURTLE, turtle_where_impl(x, y, pen));
}

void logo_setup_impl(void);
FARV_STUB(logo_setup, (void), (), BANK_SETUP, logo_setup_impl)
/* modules (core/module.c) */
void module_setup_impl(void);
NORETURN void module_missing_impl(uint8_t mod);
FARV_STUB(module_setup, (void), (), BANK_MODULES, module_setup_impl)
FAR_STUB(obj, module_op, (uint8_t op), (op), BANK_MODULES, module_dispatch)
__attribute__((noinline)) NORETURN void module_missing(uint8_t mod)
{
    FARV(BANK_MODULES, module_missing_impl(mod));
    __builtin_unreachable();
}

/* error messages: the rare parts, in bank 9 (unwind.c) */
obj  err_where_impl(obj where);
void err_obj_impl(obj o);
void err_prim_name_impl(void);
FAR_STUB(obj, err_where, (obj where), (where), BANK_CONTROL, err_where_impl)
obj current_line_impl(void);
FAR_STUB(obj, current_line, (void), (), BANK_CONTROL, current_line_impl)

/* TRACE and STEP's hooks (core/debug.c, bank 19); PAUSE and CONTINUE
   (core/pause.c, bank 17) */
obj dbg_hook_impl(uint8_t op, obj x);
obj pause_op_impl(uint8_t op);
FAR_STUB(obj, dbg_hook, (uint8_t op, obj x), (op, x), BANK_EVALSLOW, dbg_hook_impl)
FAR_STUB(obj, pause_op, (uint8_t op), (op), BANK_EVALSLOW, pause_op_impl)
FARV_STUB(err_obj, (obj o), (o), BANK_CONTROL, err_obj_impl)
/* errmsg.c's messages (bank 9, 2026-12-29: out of resident RAM); they
   throw, so these never return */
FARV_STUB(err_procref, (obj p), (p), BANK_CONTROL, err_procref_impl)
FARV_STUB(err_no_value, (obj word), (word), BANK_CONTROL, err_no_value_impl)
FARV_STUB(err_dont_know, (obj word), (word), BANK_CONTROL, err_dont_know_impl)
FARV_STUB(err_not_enough, (obj procref), (procref), BANK_CONTROL, err_not_enough_impl)
FARV_STUB(err_too_many, (obj procref), (procref), BANK_CONTROL, err_too_many_impl)
FARV_STUB(err_didnt_output, (obj callee, obj caller), (callee, caller), BANK_CONTROL, err_didnt_output_impl)
FARV_STUB(err_dont_say, (obj value), (value), BANK_CONTROL, err_dont_say_impl)
FARV_STUB(err_bad_input, (obj value), (value), BANK_CONTROL, err_bad_input_impl)
FARV_STUB(err_bad_value, (obj value), (value), BANK_CONTROL, err_bad_value_impl)
void err_too_long_impl(uint16_t line, uint8_t kind);
FARV_STUB(err_too_long, (uint16_t line, uint8_t kind), (line, kind), BANK_CONTROL, err_too_long_impl)
void err_too_big_impl(void);
__attribute__((noinline)) void err_too_big(void)
{
    FARV(BANK_CONTROL, err_too_big_impl());
    __builtin_unreachable();
}
void write_room_impl(const char *text, uint32_t n);
void write_report_impl(uint8_t r, obj name, const char *text);
FARV_STUB(write_room, (const char *text, uint32_t n), (text, n), BANK_WRITEERR, write_room_impl)
FARV_STUB(write_failed, (uint8_t r, obj name, const char *text), (r, name, text), BANK_WRITEERR, write_report_impl)
FARV_STUB(err_prim_name, (void), (), BANK_CONTROL, err_prim_name_impl)
void goto_jump_impl(void);
FARV_STUB(goto_jump, (void), (), BANK_DATA2, goto_jump_impl)
void scrunch_op_impl(uint8_t op);
obj scrunch_impl(bool set);
obj pixel_pos_impl(int16_t px, int16_t py);
FAR_STUB(obj, pixel_pos, (int16_t px, int16_t py), (px, py), BANK_EXTRA, pixel_pos_impl)
FARV_STUB(scrunch_op, (uint8_t op), (op), BANK_EXTRA, scrunch_op_impl)
__attribute__((noinline)) obj p_setscrunch(void) { return FAR(BANK_EXTRA, scrunch_impl(true)); }
__attribute__((noinline)) obj p_scrunch(void) { return FAR(BANK_EXTRA, scrunch_impl(false)); }
void macro_check_impl(obj v);
FARV_STUB(macro_check, (obj v), (v), BANK_DATA2, macro_check_impl)

void check_redefine_impl(obj name, obj bind);
FARV_STUB(check_redefine, (obj name, obj bind), (name, bind), BANK_WORKSPACE, check_redefine_impl)
FAR_STUB(bool, test_get, (void), (), BANK_TEST, test_get_impl)
FARV_STUB(catch_start, (void), (), BANK_CONTROL, catch_start_impl)
FARV_STUB(unwind_to, (uint16_t limit), (limit), BANK_CONTROL, unwind_to_impl)
FAR_STUB(bool, throw_find, (void), (), BANK_CONTROL, throw_find_impl)
FAR_STUB(bool, catch_error, (void), (), BANK_CONTROL, catch_error_impl)
FAR_STUB(bool, catch_wanted, (void), (), BANK_CONTROL, catch_wanted_impl)

obj template_setup_impl(bool is_apply);
__attribute__((noinline)) obj template_setup(bool is_apply)
{
    return FAR(BANK_LOOPS, template_setup_impl(is_apply));
}

/* A per-turtle primitive (TRT in prims.def): run it for each told
   turtle in turn, each made current first. A command runs for all; an
   operation gives the first turtle's value (and stops there). */
static __attribute__((noinline)) obj turtle_each(const struct prim *p, uint8_t bank)
{
    (void)bank;   /* the host's FAR ignores banks */
    obj r = NOVALUE;
    for (turtle_each_i = 0; turtle_each_i < told_n; ++turtle_each_i) {
        uint8_t n = told[turtle_each_i];
        if (n != turtle_num)
            turtle_select(n);
        r = FAR(bank, p->fn());
        if (r != NOVALUE)
            break;
    }
    turtle_each_i = 0;
    return r;
}

__attribute__((noinline)) obj prim_call(const struct prim *p)
{
    PROF(prim);
    if (p->bank == BANK_TURTLE_EACH)
        return turtle_each(p, BANK_TURTLE);
    if (p->bank == BANK_MOTION_EACH)
        return turtle_each(p, BANK_MOTION);
    /* banks above 15 stand in the table's 4 bits as 1 and 9 (bank.h);
       one FAR for all of them: each expands to its own bank switch */
    uint8_t b = p->bank;
    if (b == BANK_PRIM_17)
        b = BANK_WHEN;
    else if (b == BANK_PRIM_22)
        b = BANK_VOICES;
    return FAR(b, p->fn());
}

/* the songs' primitives (prims/song.c, bank 23), from their stubs in
   bank 22 (prims/voices.c) */
#include "prims/song.h"
FAR_STUB(obj, song_op, (uint8_t op), (op), BANK_SONG, song_dispatch)

/* the STOP key, in a program (error.c err_stopped) or at the prompt
   (repl.c): every sound, songs and queues too (sndbank.c snd_quiet) */
FARV_STUB(sound_stop_all, (void), (), BANK_SOUND, snd_quiet)

