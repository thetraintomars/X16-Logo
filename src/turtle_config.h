/* turtle_config.h — X16 Logo's settings for x16-kit/turtle (its
   turtle_place.h says what each means): the engine in code bank 4
   (BANK_TURTLE) with the turtle primitives, the lines past the edges in
   bank 17 (BANK_LINES, with FILLED's outline), reached through far.c's
   turtle_line; several turtles' slots in bank 14 (BANK_TURTLES); the
   sprites' VRAM; WHEN [touching]'s sprite note; core/divide.c's arithmetic; and the hooks, Logo's
   services/turtle.c (in bank 4): turtles that move by themselves
   (services/motion.h's table), the turtle's sprite (hal.h spr_set),
   FILLED's points and their wrap offsets, SETSCRUNCH (prims/scrunch.c),
   UCBLogo's graphics shown on the first move, CLEARSCREEN clearing for
   the first of the told turtles only, and the start-up's sprites and
   motion table. */
#ifndef LOGO_TURTLE_CONFIG_H
#define LOGO_TURTLE_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

#if defined(HAL_X16)
#define TURTLE_BANK 4
#define TURTLE_LINES_BANK 17
#define TURTLE_MANY_BANK 14   /* several turtles: TELL WHO (turtles.c) */
#endif
/* the sprites' VRAM (x16/vera.h's map) */
#define SPR_VRAM_TURTLE 0x18400UL
#define SPR_VRAM_TRIANGLE 0x13100UL
#define SPR_VRAM_SHAPES_A 0x13A00UL
#define SPR_VRAM_SHAPES_B 0x19600UL
#define SPR_SHAPES_IN_A 9
#if !defined(LOGO_SELFTEST)   /* (the hardware self-test has no Logo) */
void spr_note(uint8_t n, int16_t x, int16_t y, bool visible);   /* services/motion_res.c */
#define SPR_NOTE(n, x, y, visible) spr_note(n, x, y, visible)   /* WHEN [touching] */
#endif
void motion_stop_all(void);
#define TURTLE_ON_HOME_ALL() motion_stop_all()   /* SETRES: the moving turtles stop */
#define TURTLE_LINE turtle_line
void turtle_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c, uint8_t how);
#include "core/divide.h"
#define TURTLE_SMOD32 smod32
#define TURTLE_SDIV32 sdiv32
#define TURTLE_UDIV16 udiv16
#define TURTLE_UDIV32 udiv32

/* services/turtle.c (bank 4) and the others named */
void motion_pull(void);
void turtle_motion_push_impl(bool force);
void motion_note(bool force);
void motion_aim(void);
void place_sprite(void);
void turtle_hide_sprite(void);
void logo_show_graphics(void);
void logo_turtle_init(void);
void poly_note(int16_t x, int16_t y);
extern bool poly_on;
extern int16_t poly_ox, poly_oy;
void motion_screen(void);
extern uint8_t turtle_each_i;
extern uint8_t scrunched;
extern int32_t sc_xy[2];
void scrunch_op(uint8_t op);
#define TURTLE_PULL() motion_pull()
#define TURTLE_PUSH() turtle_motion_push_impl(false)
#define TURTLE_NOTE() motion_note(false)
#define TURTLE_TURNED() motion_aim()
#define TURTLE_PLACE() place_sprite()
#define TURTLE_HIDE() turtle_hide_sprite()
#define TURTLE_ON_DRAW() logo_show_graphics()
#define TURTLE_ON_POINT(x, y)                                                                      \
    do {                                                                                           \
        if (poly_on)                                                                               \
            poly_note(x, y);                                                                       \
    } while (0)
#define TURTLE_WOX poly_ox
#define TURTLE_WOY poly_oy
#define TURTLE_ON_EDGE() motion_screen()
#define TURTLE_ON_INIT() logo_turtle_init()
#define TURTLE_CS_CLEANS (turtle_each_i == 0)
#define TURTLE_SCALED scrunched
#define TURTLE_SCALE_IN() scrunch_op(0)  /* SC_IN (services/turtle.h) */
#define TURTLE_SCALE_OUT() scrunch_op(1) /* SC_OUT */
#define TURTLE_XY sc_xy

#endif
