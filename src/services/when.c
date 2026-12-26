/* when.c — WHEN handlers (Step 9d): run a list when something happens.
 *
 *   WHEN [touching 1 2] [setspeed 0 print "crash]
 *   WHEN [touching 1 2] []      removes it;  CLEARWHENS removes all
 *   WHENS                       [[condition instructions] ...]
 *
 * Conditions (EVK_* in motion.h):
 *   [touching a b]  turtles a and b overlap (16x16 sprite boxes, shown)
 *   [touching a]    turtle a overlaps any other shown turtle
 *   [edge a]        an edge stopped moving turtle a (FENCE, or WINDOW's
 *                   limit)
 *   [every n]       every n frames (60 = a second)
 *   [click]         a mouse button was pressed
 *   [key]           a key is waiting (each time: the handler reads one
 *                   with READCHAR; not at the prompt, where the keys
 *                   are yours, so a key handler can't lock you out)
 *   [over a c]      the pixel under turtle a's centre is colour c
 *   [ontile a n]    turtle a's centre is in a cell holding tile n
 *                   (Step 9e; services/tiles.c)
 *   [beat]          a beat of the song playing (prims/song.c)
 * The first five are checked by the 60 Hz interrupt (x16/motion.s
 * events; services/motion_res.c on the host), so nothing is missed
 * while Logo is busy; KEY, OVER and ONTILE by the Logo side, once a frame
 * (when_poll). A handler fires as its condition becomes true (EVERY,
 * CLICK and KEY each time); it runs once per firing.
 *
 * Running (eval.c): between instructions, in each frame of WAIT, and
 * at the prompt (repl.c), a fired handler runs as a
 * call of a procedure of no inputs (when_proc[h]; its name, for errors,
 * is the list [WHEN condition]), one at a time, taking turns: after
 * handler h runs, the search starts at h + 1, so a handler that is
 * always due (EVERY 4 whose instructions take 5 frames) can't starve
 * the others. STOP ends it. WHEN ... [] and CLEARWHENS remove handlers,
 * and so does the STOP key (when_stop_all: Tim, 2026-12-17), which also
 * stops every turtle moving by itself; an error in a handler stops the
 * program and the handler stays (Tim: a live system).
 *
 * The table of handlers is in bank 5 (motion.h EV_*), next to the
 * motion table, for the interrupt; the procedures are here, resident
 * (GC roots: eval.c). Code bank BANK_WHEN (17).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank17.text" rodata = ".bank17.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/parse.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"
#include "services/motion.h"
#include "prims/song.h"
#include "services/tiles.h"

obj when_proc[WHEN_MAX];   /* resident: GC roots (eval.c eval_gc_mark) */
/* the tile in cell (col, row), 0 if none or outside the grid (WHEN
   [ontile ...]): read here, not in tiles.c, so WHEN works without the
   games module (the copy is in bank 5, tiles.h) */
static uint8_t tile_at(int16_t col, int16_t row)
{
    if (col < 0 || row < 0 || col >= TILE_COLS || row >= TILE_ROWS)
        return 0;
    uint8_t t;
    mt_xfer(0xFF, TS_TILE + (uint16_t)row * TILE_COLS + (uint16_t)col, 1, &t, MT_READ);
    return t;
}
uint8_t gfx_read_far(int16_t x, int16_t y);   /* far.c */

/* a handler's table entry (fields EV_KIND..EV_FIRE, one copy) */
struct ev {
    uint8_t kind, a, b;
    uint16_t n, count;
    uint8_t st, fire;
} __attribute__((packed));

static void get_ev(uint8_t h, struct ev *e) { mt_xfer(h, EV_KIND, 9, (uint8_t *)e, MT_READ); }

/* is x the word w (case ignored)? */
static bool is_w(obj x, const char *w) { return is_word(x) && word_canon(x) == word_canon(intern_cstr(w)); }

/* The conditions, as a table: each one's word, kind, and inputs (up to
   two): T a turtle (1-TURTLES, kept as its index 0-31), C a colour
   (0-255), N frames (1-65535), I a tile (1-TILES). TOUCHING comes
   twice, with two turtles or one. A table, not a chain of IFs: in C on
   the 6502 every branch's argument checks were costly (Step 9e). */
static const struct {
    char word[9];
    uint8_t kind;
    char in[3];
} conds[] = {
    {"touching", EVK_TOUCH2, "TT"}, {"touching", EVK_TOUCH1, "T"},
    {"edge", EVK_EDGE, "T"},        {"over", EVK_OVER, "TC"},
    {"every", EVK_EVERY, "N"},      {"click", EVK_CLICK, ""},
    {"key", EVK_KEY, ""},           {"ontile", EVK_ONTILE, "TI"},
    {"beat", EVK_BEAT, ""},
};

/* input x as its kind t wants it; else the condition c is bad */
static uint16_t input(obj x, char t, obj c)
{
    num n;
    int32_t v;
    int32_t lo = t == 'C' ? 0 : 1;
    int32_t hi = t == 'T' ? MT_N : t == 'C' ? 255 : t == 'I' ? TILES : 65535;
    if (!num_of(x, &n) || !num_to_int(&n, &v) || v < lo || v > hi)
        err_bad_input(c);
    return (uint16_t)(t == 'T' ? v - 1 : v);
}

/* the condition list as a table entry (kind, a, b, n); errors name it */
static void parse(obj c, struct ev *e)
{
    *e = (struct ev){0};
    if (!is_list(c) || c == NIL)
        err_bad_input(c);
    obj w = car(c), r = cdr(c);
    uint8_t args = 0;
    for (obj l = r; l != NIL; l = cdr(l))
        ++args;
    for (uint8_t k = 0; k < sizeof conds / sizeof conds[0]; ++k) {
        if (__builtin_strlen(conds[k].in) != args || !is_w(w, conds[k].word))
            continue;
        e->kind = conds[k].kind;
        for (uint8_t i = 0; i < args; ++i, r = cdr(r)) {
            char t = conds[k].in[i];
            uint16_t v = input(car(r), t, c);
            if (t == 'N')
                e->n = v;
            else if (i == 0)
                e->a = (uint8_t)v;
            else
                e->b = (uint8_t)v;
        }
        if (e->kind == EVK_TOUCH2 && e->a == e->b)
            err_bad_input(c);   /* a turtle can't touch itself */
        return;
    }
    err_bad_input(c);
}

/* ev_on / ev_logo: which checkers have work (motion.h) */
static void flags(void)
{
    uint8_t on = 0, logo = 0;
    for (uint8_t h = 0; h < WHEN_MAX; ++h) {
        uint8_t k = mt_get(EV_KIND, h);
        if (k >= EVK_KEY)
            logo = 1;
        else if (k)
            on = 1;
    }
    ev_on = on;
    ev_logo = logo;
    if (on || logo)
        motion_irq_start();   /* the dispatcher runs the checks */
}

static void drop(uint8_t h)
{
    mt_set(EV_KIND, h, EVK_NONE);
    when_proc[h] = NIL;
}

/* WHEN condition instructions */
obj p_when(void)
{
    obj c = pargs[0], l = pargs[1];
    if (!is_list(l))
        err_bad_input(l);
    struct ev e, t;
    parse(c, &e);
    int8_t h = -1, spare = -1;
    for (uint8_t i = 0; i < WHEN_MAX; ++i) {   /* the same condition again? */
        get_ev(i, &t);
        if (!t.kind) {
            if (spare < 0)
                spare = (int8_t)i;
        } else if (t.kind == e.kind && t.a == e.a && t.b == e.b && t.n == e.n) {
            h = (int8_t)i;
        }
    }
    if (l == NIL) {   /* WHEN condition []: remove it */
        if (h >= 0)
            drop((uint8_t)h);
        flags();
        return NOVALUE;
    }
    if (h < 0)
        h = spare;
    _Static_assert(WHEN_MAX == 16, "the message below says 16");
    if (h < 0)
        err_simple(0, BSTR("Too many WHENs (16)"));
    /* its procedure: no inputs, one line (the instructions), named
       [WHEN condition] for error messages (error.c err_procref) */
    obj name = cons(c, NIL);
    PROTECT(name);
    name = cons(intern_cstr(BSTR("WHEN")), name);
    PROTECT(name);
    obj fb = cons(l, NIL);
    fb = cons(NIL, cons(fb, NIL));
    PROTECT(fb);
    obj p = node_new(T_PROC, name, fb, NIL);
    UNPROTECT(3);
    when_proc[h] = p;
    /* the table: kind last, so the checker never sees half an entry */
    e.st = e.kind == EVK_BEAT ? sg_beats : 0;   /* beats so far don't count */
    e.fire = 0;
    e.count = e.kind == EVK_CLICK ? ms_clicks : 0;   /* earlier presses don't count */
    uint8_t kind = e.kind;
    e.kind = EVK_NONE;
    mt_xfer((uint8_t)h, EV_KIND, 9, (uint8_t *)&e, MT_WRITE);
    mt_set(EV_KIND, (uint8_t)h, kind);
    flags();
    return NOVALUE;
}

/* CLEARWHENS: no handlers */
obj p_clearwhens(void)
{
    for (uint8_t h = 0; h < WHEN_MAX; ++h)
        drop(h);
    flags();
    return NOVALUE;
}

/* WHENS: [[condition instructions] ...] in table order */
obj p_whens(void)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    for (uint8_t h = 0; h < WHEN_MAX; ++h) {
        obj p = when_proc[h];
        if (p == NIL)
            continue;
        obj pair = cons(car(proc_lines(p)), NIL);   /* the instructions */
        pair = cons(car(cdr(node_a(p))), pair);     /* the condition */
        lb_add(&lb, pair);
    }
    UNPROTECT(1);
    return lb.head;
}

/* ev_any is set: do the Logo side's checks (KEY unless at the prompt,
   OVER), and say whether any handler has fired */
static void stop_all(void);

BANKED_ENTRY bool when_poll_impl(uint8_t how)
{
    if (how == WHEN_STOP) {
        stop_all();
        return false;
    }
    bool at_prompt = how == WHEN_PROMPT;
    if (!ev_any)
        return false;
    ev_any = 0;
    bool any = false;
    for (uint8_t h = 0; h < WHEN_MAX; ++h) {
        struct ev e;
        get_ev(h, &e);
        if (e.kind >= EVK_KEY) {
            uint8_t now = 0;
            if (e.kind == EVK_BEAT) {   /* a beat since last time (song.c) */
                now = sg_beats;
                if (now != e.st)
                    mt_set(EV_FIRE, h, e.fire = 1);
                mt_set(EV_ST, h, now);
                any |= e.fire;
                continue;
            } else if (e.kind == EVK_KEY) {
                now = !at_prompt && con_keyp();
            } else {
                struct {
                    int16_t x, y;
                    uint8_t vis;
                } __attribute__((packed)) s;
                mt_xfer(e.a, SP_XL, 5, (uint8_t *)&s, MT_READ);
                if (e.kind == EVK_OVER)
                    now = s.vis && gfx_read_far(s.x, s.y) == e.b;   /* (gfx_read is bank 13's) */
                else   /* ONTILE: the 8x8 cell its centre is in (shown or not) */
                    now = tile_at(s.x >> 3, s.y >> 3) == e.b;
            }
            /* KEY fires every time a key is waiting, not just as one
               arrives: keys typed ahead wait in the keyboard queue and
               the handler reads one each time (it must, or it runs
               again at once) */
            if (now && (!e.st || e.kind == EVK_KEY))
                mt_set(EV_FIRE, h, e.fire = 1);
            mt_set(EV_ST, h, now);
        }
        any |= e.kind && e.fire;
    }
    return any;
}

/* the next handler to run: the first fired one from when_next on,
   round the table (its firing taken), or NIL */
static uint8_t when_next
#if defined(HAL_X16)
    __attribute__((section(".bank17.data")))   /* not resident RAM */
#endif
    ;

BANKED_ENTRY obj when_take_impl(void)
{
    uint8_t h = when_next;
    for (uint8_t k = 0; k < WHEN_MAX; ++k, h = (uint8_t)((h + 1) % WHEN_MAX))
        if (when_proc[h] != NIL && mt_get(EV_FIRE, h)) {
            mt_set(EV_FIRE, h, 0);
            when_next = (uint8_t)((h + 1) % WHEN_MAX);
            return when_proc[h];
        }
    return NIL;
}

/* The STOP key (error.c err_stopped; at an empty prompt, repl.c),
   as when_poll(WHEN_STOP): no handlers, and no turtle moving by itself.
   Each stops where it is: with MF_MOVING clear, its position is read
   back from the table when next used, as when FENCE stops one at an
   edge (turtle.c motion_pull). */
static void stop_all(void)
{
    p_clearwhens();
    for (uint8_t i = 0; i < MT_N; ++i)
        mt_flags(i, MF_MOVING, 0);
}

/* The tile primitives' table entries (W17 in prims.def): their code is
   in the games module's bank (services/tiles.c, BANK_TILES), which the
   table's 4 bits can't name; tiles_op (far.c) goes there. */
obj p_deftile(void) { return tiles_op(TOP_DEFTILE); }
obj p_settile(void) { return tiles_op(TOP_SETTILE); }
obj p_tile(void) { return tiles_op(TOP_TILE); }
obj p_cleartiles(void) { return tiles_op(TOP_CLEARTILES); }
