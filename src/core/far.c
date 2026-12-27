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

__attribute__((noinline)) obj proc_cache(obj proc)
{
    return FAR(BANK_FRONT, proc_cache_impl(proc));
}

__attribute__((noinline)) void repl_run(void) { FARV(BANK_REPL, repl_run_impl()); }

void prefix_apply_impl(char *name);
__attribute__((noinline)) void prefix_apply(char *name) { FARV(BANK_REPL, prefix_apply_impl(name)); }

/* front end (bank 1) entry points used by the REPL (bank 7) */
int8_t reader_parse_impl(const char *s, uint16_t len, bool more, obj *out);
void   proc_define_impl(obj name, obj formals, obj lines, uint8_t pf);
__attribute__((noinline)) int8_t reader_parse(const char *s, uint16_t len, bool more, obj *out)
{
    return FAR(BANK_FRONT, reader_parse_impl(s, len, more, out));
}
__attribute__((noinline)) void proc_define(obj name, obj formals, obj lines, uint8_t pf)
{
    FARV(BANK_DEFINE, proc_define_impl(name, formals, lines, pf));
}

void turtle_start_impl(void);
void turtles_init_impl(void);
__attribute__((noinline)) void turtle_start(void)
{
    FARV(BANK_TURTLE, turtle_start_impl());
    FARV(BANK_TURTLES, turtles_init_impl());
}

void turtles_set_impl(obj x, bool show);
__attribute__((noinline)) void turtles_set(obj x, bool show) { FARV(BANK_TURTLES, turtles_set_impl(x, show)); }
obj p_who(void);
__attribute__((noinline)) obj turtles_who(void) { return FAR(BANK_TURTLES, p_who()); }

/* the turtle-free drawing commands (prims/draw.c, bank 14) reach the
   pixel reader and FILL's flood (bank 13) through these */
__attribute__((noinline)) uint8_t gfx_read_far(int16_t x, int16_t y)
{
    return FAR(BANK_GRAPHICS2, gfx_read(x, y));
}
void fill_at_impl(int16_t x, int16_t y, uint8_t pen);
__attribute__((noinline)) void fill_at(int16_t x, int16_t y, uint8_t pen)
{
    FARV(BANK_GRAPHICS2, fill_at_impl(x, y, pen));
}

uint8_t shape_arg_impl(obj x);
__attribute__((noinline)) uint8_t shape_arg(obj x) { return FAR(BANK_TURTLES, shape_arg_impl(x)); }
obj shape_obj_impl(uint8_t s);
__attribute__((noinline)) obj shape_obj(uint8_t s) { return FAR(BANK_TURTLES, shape_obj_impl(s)); }

void turtle_resize_impl(void);
__attribute__((noinline)) void turtle_resize(void) { FARV(BANK_TURTLE, turtle_resize_impl()); }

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
void turtle_aim_impl(fix16 s);
__attribute__((noinline)) void turtle_aim(fix16 s)
{
    FARV(BANK_TURTLE, turtle_aim_impl(s));
}
void turtle_trail_impl(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c);
__attribute__((noinline)) void turtle_trail(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c)
{
    FARV(BANK_LINES, turtle_trail_impl(x0, y0, x1, y1, c));
}
void tiles_redraw_impl(void);
__attribute__((noinline)) void tiles_redraw(void)
{
    if (!(mod_out & MOD_GAMES))
        FARV(BANK_TILES, tiles_redraw_impl());
}
/* the tile primitives (tiles.c), from their stubs in BANK_WHEN (when.c) */
__attribute__((noinline)) obj tiles_op(uint8_t op) { return FAR(BANK_TILES, tiles_dispatch(op)); }
bool when_poll_impl(uint8_t how);
__attribute__((noinline)) bool when_poll(uint8_t how) { return FAR(BANK_WHEN, when_poll_impl(how)); }
obj when_take_impl(void);
__attribute__((noinline)) obj when_take(void) { return FAR(BANK_WHEN, when_take_impl()); }
void turtle_motion_push_impl(bool force);
__attribute__((noinline)) void turtle_motion_push(bool force)
{
    FARV(BANK_TURTLE, turtle_motion_push_impl(force));
}
void turtle_line_impl(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c, uint8_t how);
__attribute__((noinline)) void turtle_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c,
                                           uint8_t how)
{
    FARV(BANK_LINES, turtle_line_impl(x0, y0, x1, y1, c, how));
}

void turtle_select_impl(uint8_t n);
__attribute__((noinline)) void turtle_select(uint8_t n) { FARV(BANK_TURTLES, turtle_select_impl(n)); }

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
__attribute__((noinline)) obj array_item(obj arr, uint16_t i)
{
    return FAR(BANK_DATA2, array_item_impl(arr, i));
}
__attribute__((noinline)) obj list_to_array(obj list, int16_t origin)
{
    return FAR(BANK_DATA2, list_to_array_impl(list, origin));
}
__attribute__((noinline)) obj array_to_list(obj arr)
{
    return FAR(BANK_DATA2, array_to_list_impl(arr));
}

obj vararg_setup_impl(obj proc);
__attribute__((noinline)) obj vararg_setup(obj proc)
{
    return FAR(BANK_LOOPS, vararg_setup_impl(proc));
}

/* the variables set at start-up (startvars.c) */
void start_vars_impl(void);
__attribute__((noinline)) void start_vars(void) { FARV(BANK_FILES2, start_vars_impl()); }

/* library autoload (repl.c): the procedure for word, or NIL */
obj autoload_impl(obj word);
__attribute__((noinline)) obj proc_autoload(obj word)
{
    return FAR(BANK_REPL, autoload_impl(word));
}

/* numbers to and from text (numtext.c) */
bool    num_parse_impl(const char *s, uint8_t len, num *out);
uint8_t num_format_impl(const num *n, char *buf);
__attribute__((noinline)) bool num_parse(const char *s, uint8_t len, num *out)
{
    return FAR(BANK_CONTROL, num_parse_impl(s, len, out));
}
__attribute__((noinline)) uint8_t num_format(const num *n, char *buf)
{
    return FAR(BANK_CONTROL, num_format_impl(n, buf));
}

void print_obj_impl(obj o, uint8_t how, putc_fn put);
__attribute__((noinline)) void print_obj(obj o, uint8_t how, putc_fn put)
{
    FARV(BANK_EXTRA, print_obj_impl(o, how, put));
}

uint8_t loop_start_impl(uint8_t ctl);
uint8_t loop_step_impl(obj v);
__attribute__((noinline)) uint8_t loop_start(uint8_t ctl)
{
    return FAR(BANK_LOOPS, loop_start_impl(ctl));
}
__attribute__((noinline)) uint8_t loop_step(obj v) { return FAR(BANK_LOOPS, loop_step_impl(v)); }
uint8_t sort_step_impl(obj v);
obj hof_impl(uint8_t op, obj v);
__attribute__((noinline)) obj hof(uint8_t op, obj v) { return FAR(BANK_SORT, hof_impl(op, v)); }
__attribute__((noinline)) uint8_t sort_step(obj v) { return FAR(BANK_SORT, sort_step_impl(v)); }
uint8_t cond_start_impl(void);
uint8_t cond_step_impl(obj v);
__attribute__((noinline)) uint8_t cond_start(void) { return FAR(BANK_SORT, cond_start_impl()); }
__attribute__((noinline)) uint8_t cond_step(obj v) { return FAR(BANK_SORT, cond_step_impl(v)); }
obj parse_impl(bool run);
__attribute__((noinline)) obj p_parse(void) { return FAR(BANK_FRONT, parse_impl(false)); }
__attribute__((noinline)) obj p_runparse(void) { return FAR(BANK_FRONT, parse_impl(true)); }

/* bank 20 (BANK_EXTRA) primitives: the table can't name the bank */
obj fulltext_impl(void);
obj arity_impl(void);
__attribute__((noinline)) obj p_fulltext(void) { return FAR(BANK_EXTRA, fulltext_impl()); }
__attribute__((noinline)) obj p_arity(void) { return FAR(BANK_EXTRA, arity_impl()); }
bool fixed_primitive_impl(obj bind);
__attribute__((noinline)) bool fixed_primitive(obj bind) { return FAR(BANK_REDEF, fixed_primitive_impl(bind)); }
obj case_cond_impl(void);
__attribute__((noinline)) obj case_cond(void) { return FAR(BANK_SORT, case_cond_impl()); }
uint8_t cascade_step_impl(obj v);
__attribute__((noinline)) uint8_t cascade_step(obj v) { return FAR(BANK_CASCADE, cascade_step_impl(v)); }

/* the drum kit's names (prims/drums.c, bank 24), for PATTERN and SETDRUM */
uint8_t drum_of_impl(obj x);
uint16_t kit_step_impl(obj x);
uint16_t pitch_impl(obj x, uint8_t kind);
__attribute__((noinline)) uint8_t drum_of(obj x) { return FAR(BANK_DRUMS, drum_of_impl(x)); }
__attribute__((noinline)) uint16_t kit_step(obj x) { return FAR(BANK_DRUMS, kit_step_impl(x)); }
__attribute__((noinline)) uint16_t pitch_far(obj x, uint8_t kind) { return FAR(BANK_DRUMS, pitch_impl(x, kind)); }
obj repeat_next_slow_impl(obj oi, obj oc);
__attribute__((noinline)) obj repeat_next_slow(obj oi, obj oc) { return FAR(BANK_EVALSLOW, repeat_next_slow_impl(oi, oc)); }
void dont_say_impl(obj v);
__attribute__((noinline)) void dont_say(obj v) { FARV(BANK_PRIMS, dont_say_impl(v)); }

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
__attribute__((noinline)) void edit_fill(obj x) { FARV(BANK_WORKSPACE, edit_fill_impl(x)); }
__attribute__((noinline)) int edit_op(uint8_t op, char *p, uint16_t n) { return FAR(BANK_FILES2, ed_op(op, p, n)); }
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
__attribute__((noinline)) bool num_mul_overflow_far(int32_t a, int32_t b, int32_t *r)
{
    return FAR(BANK_ARITH, num_mul_overflow(a, b, r));
}

float atan2_impl(float y, float x);
__attribute__((noinline)) float maths_atan2(float y, float x) { return FAR(BANK_MATHS, atan2_impl(y, x)); }

/* RT LT SETH (prims/graphics.c): an angle past +-TURTLE_LIMIT (prims/angle.c) */
bool angle_big_impl(obj a, fix16 *r);
__attribute__((noinline)) bool angle_big(obj a, fix16 *r) { return FAR(BANK_MORE, angle_big_impl(a, r)); }

/* TOWARDS, DISTANCE (prims/aim.c): turtle n's position (turtle.c) */
void turtle_pos_of_impl(uint8_t n, fix16 *x, fix16 *y);
__attribute__((noinline)) void turtle_pos_of(uint8_t n, fix16 *x, fix16 *y)
{
    FARV(BANK_TURTLE, turtle_pos_of_impl(n, x, y));
}

bool turtle_where_impl(int16_t *x, int16_t *y, uint8_t *pen);
__attribute__((noinline)) bool turtle_pixel(int16_t *x, int16_t *y, uint8_t *pen)
{
    turtle_first();
    return FAR(BANK_TURTLE, turtle_where_impl(x, y, pen));
}

void logo_setup_impl(void);
__attribute__((noinline)) void logo_setup(void) { FARV(BANK_SETUP, logo_setup_impl()); }
/* modules (core/module.c) */
void module_setup_impl(void);
NORETURN void module_missing_impl(uint8_t mod);
__attribute__((noinline)) void module_setup(void) { FARV(BANK_MODULES, module_setup_impl()); }
__attribute__((noinline)) obj module_op(uint8_t op) { return FAR(BANK_MODULES, module_dispatch(op)); }
__attribute__((noinline)) NORETURN void module_missing(uint8_t mod)
{
    FARV(BANK_MODULES, module_missing_impl(mod));
    __builtin_unreachable();
}

/* error messages: the rare parts, in bank 9 (unwind.c) */
obj  err_where_impl(obj where);
void err_obj_impl(obj o);
void err_prim_name_impl(void);
__attribute__((noinline)) obj err_where(obj where) { return FAR(BANK_CONTROL, err_where_impl(where)); }
obj current_line_impl(void);
__attribute__((noinline)) obj current_line(void) { return FAR(BANK_CONTROL, current_line_impl()); }

/* TRACE and STEP's hooks (core/debug.c, bank 19); PAUSE and CONTINUE
   (core/pause.c, bank 17) */
obj dbg_hook_impl(uint8_t op, obj x);
obj pause_op_impl(uint8_t op);
__attribute__((noinline)) obj dbg_hook(uint8_t op, obj x) { return FAR(BANK_EVALSLOW, dbg_hook_impl(op, x)); }
__attribute__((noinline)) obj pause_op(uint8_t op) { return FAR(BANK_EVALSLOW, pause_op_impl(op)); }
__attribute__((noinline)) void err_obj(obj o) { FARV(BANK_CONTROL, err_obj_impl(o)); }
void err_too_long_impl(uint16_t line, uint8_t kind);
__attribute__((noinline)) void err_too_long(uint16_t line, uint8_t kind)
{
    FARV(BANK_CONTROL, err_too_long_impl(line, kind));
}
void err_too_big_impl(void);
__attribute__((noinline)) void err_too_big(void)
{
    FARV(BANK_CONTROL, err_too_big_impl());
    __builtin_unreachable();
}
void write_room_impl(const char *text, uint32_t n);
void write_report_impl(uint8_t r, obj name, const char *text);
__attribute__((noinline)) void write_room(const char *text, uint32_t n)
{
    FARV(BANK_WRITEERR, write_room_impl(text, n));
}
__attribute__((noinline)) void write_failed(uint8_t r, obj name, const char *text)
{
    FARV(BANK_WRITEERR, write_report_impl(r, name, text));
}
__attribute__((noinline)) void err_prim_name(void) { FARV(BANK_CONTROL, err_prim_name_impl()); }
void goto_jump_impl(void);
__attribute__((noinline)) void goto_jump(void) { FARV(BANK_DATA2, goto_jump_impl()); }
void scrunch_op_impl(uint8_t op);
obj scrunch_impl(bool set);
obj pixel_pos_impl(int16_t px, int16_t py);
__attribute__((noinline)) obj pixel_pos(int16_t px, int16_t py) { return FAR(BANK_EXTRA, pixel_pos_impl(px, py)); }
__attribute__((noinline)) void scrunch_op(uint8_t op) { FARV(BANK_EXTRA, scrunch_op_impl(op)); }
__attribute__((noinline)) obj p_setscrunch(void) { return FAR(BANK_EXTRA, scrunch_impl(true)); }
__attribute__((noinline)) obj p_scrunch(void) { return FAR(BANK_EXTRA, scrunch_impl(false)); }
void macro_check_impl(obj v);
__attribute__((noinline)) void macro_check(obj v) { FARV(BANK_DATA2, macro_check_impl(v)); }

void check_redefine_impl(obj name, obj bind);
__attribute__((noinline)) void check_redefine(obj name, obj bind)
{
    FARV(BANK_WORKSPACE, check_redefine_impl(name, bind));
}
__attribute__((noinline)) bool test_get(void) { return FAR(BANK_TEST, test_get_impl()); }
__attribute__((noinline)) void catch_start(void) { FARV(BANK_CONTROL, catch_start_impl()); }
__attribute__((noinline)) void unwind_to(uint16_t limit) { FARV(BANK_CONTROL, unwind_to_impl(limit)); }
__attribute__((noinline)) bool throw_find(void) { return FAR(BANK_CONTROL, throw_find_impl()); }
__attribute__((noinline)) bool catch_error(void) { return FAR(BANK_CONTROL, catch_error_impl()); }
__attribute__((noinline)) bool catch_wanted(void) { return FAR(BANK_CONTROL, catch_wanted_impl()); }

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
__attribute__((noinline)) obj song_op(uint8_t op) { return FAR(BANK_SONG, song_dispatch(op)); }

/* the STOP key, in a program (error.c err_stopped) or at the prompt
   (repl.c): every sound, songs and queues too (sndbank.c snd_quiet) */
__attribute__((noinline)) void sound_stop_all(void) { FARV(BANK_SOUND, snd_quiet()); }

