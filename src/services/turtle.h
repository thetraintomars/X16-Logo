/*
 * turtle.h — Logo's turtles over x16-kit/turtle (2026-12-28): the engine
 * (its turtle.h: fix16, the moves, the edge and pen modes, the lines past
 * the edges) is the kit's, with Logo's settings and hooks in
 * src/turtle_config.h. Logo's own here: several turtles, their shapes,
 * FILLED, SETSCRUNCH, and the hooks' side (services/turtle.c).
 */
#ifndef SERVICES_TURTLE_H
#define SERVICES_TURTLE_H

#include "core/obj.h"
#include "hal/hal.h"
#include <stdbool.h>
#include <stdint.h>
/* x16-kit/turtle's (by <>: "turtle.h" here would be this file) */
#include <turtle.h>

/* ---- several turtles (Step 8c; services/turtles.c, bank 14) ----------
   Turtles 1..TURTLES; turtle n shows as sprite n (hal.h). The engine
   below works on the current turtle, whose state is turtle_cur; the
   others' state waits in bank 14 (turtles.c), and turtle_select(n)
   swaps turtle n in. TELL sets the told list; a primitive marked "per
   turtle" in prims.def (TRT) runs once for each told turtle, selected
   in turn (turtle_each in far.c). Position, heading, pen (up or down,
   colour), shown and shape belong to each turtle; the edge mode,
   FILLED's recording and the screen are shared. */
#define TURTLES SPR_TURTLES
/* struct turtle_state, PM_*: the kit's; its shape: 0 the turtle,
   1..SPR_SHAPES, SHAPE_TRIANGLE */
#define SHAPE_TRIANGLE (SPR_SHAPES + 1)   /* SETSH "triangle */
/* SETSH's input as a shape number, and a shape number as SHAPE outputs
   it (prims/shapes.c, bank 14; from any bank through far.c) */
uint8_t shape_arg(obj x);
bool angle_big(obj a, fix16 *r);   /* RT LT SETH: an angle past the limit, within +-360 (prims/angle.c) */
obj shape_obj(uint8_t s);
/* turtle_cur (the current turtle) and turtle_ink: the kit's */
extern uint8_t turtle_num;               /* its number, 1..TURTLES */
extern uint8_t told[TURTLES], told_n;    /* TELL's turtles, in order */
extern bool told_list;                   /* TELL was given a list (WHO) */
extern uint8_t turtle_each_i;            /* turtle_each: index in told */
void turtle_select(uint8_t n);           /* from any bank (far.c) */
/* turtle n's position (n 0: the first told turtle), moving or not;
   from any bank (far.c) */
void turtle_pos_of(uint8_t n, fix16 *x, fix16 *y);
/* tell turtles x (a number or list; errors name the running primitive),
   show: as TELL; and the told turtles as WHO gives them. From any bank
   (far.c), for ASK and EACH (loops.c). */
void turtles_set(obj x, bool show);
obj  turtles_who(void);
void turtles_init(void);                 /* turtles.c: after turtle_init */
void turtle_resize(void);                /* the screen's size changed (far.c) */
void turtles_home_all(void);             /* turtles.c: every turtle home, heading 0 */

/* SETSCRUNCH (prims/scrunch.c, bank 20, through far.c): scrunched is
   set when the factors aren't 1 1. scrunch_op converts the pair in
   sc_xy in place (resident cells: cheaper on the 6502 than pointers to
   locals): SC_IN turtle steps to screen units (times the factors),
   SC_OUT back, SC_PIX back for whole pixels (int16 values) */
extern uint8_t scrunched;
extern fix16 sc_xy[2];
enum { SC_IN, SC_OUT, SC_PIX };
void scrunch_op(uint8_t op);
obj pixel_pos(int16_t px, int16_t py);   /* MOUSEPOS: a pixel as [x y] steps */
/* the engine's calls (turtle_init, turtle_forward ... turtle_mode): the
   kit's; turtle_init also loads the sprites and clears the motion table
   (logo_turtle_init, its TURTLE_ON_INIT) */
void  turtle_setshape(uint8_t s);       /* 0..SPR_SHAPES, SHAPE_TRIANGLE */
/* the turtle's pixel and pen colour, false if the pixel is off the
   screen; from any bank (far.c) */
bool  turtle_pixel(int16_t *x, int16_t *y, uint8_t *pen);

/* FILLED: recording the turtle's points (turtle.c). .POLYSTART
   (prims/fill.c) starts it; .POLYEND (prims/fill.c) takes poly_pts and turns it off, as does
   the REPL at the prompt. turtle_outline draws the polygon from n points
   on the evaluator stack from base; from any bank (far.c). */
#define POLY_MAX 1000
extern bool poly_on, poly_over;
extern uint16_t poly_n;
extern obj poly_pts;
extern int16_t poly_ox, poly_oy;
void  turtle_outline(uint16_t base, uint16_t n);
/* turtle_mode_now (the edge mode; motion.c reads it) and the trig: the
   kit's. turtle_line: far.c's way into the kit's turtle_edge_line, in
   bank 17 (src/turtle_config.h's TURTLE_LINE) */
void turtle_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c, uint8_t how);

#endif
