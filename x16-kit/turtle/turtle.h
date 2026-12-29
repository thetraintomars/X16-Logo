/* turtle.h — turtle graphics for the Commander X16: a turtle with a
   position and heading in 16.16 fixed point, that moves and turns,
   drawing with its pen on x16-kit/gfx's screen, past the edges wrapped,
   clipped or fenced. Part of x16-kit (MIT licence; see README.md). From
   X16 Logo's services/turtle.c and lines.c: plain integers only, the
   same on the X16 and a PC, so a picture's checksum is the same on both.
   Settings and the program's hooks: turtle_place.h.

   Coordinates: the origin at the screen's centre, y up; a heading in
   degrees clockwise from north, in [0, 360). Pixel = (width / 2 +
   round(x), height / 2 - round(y)). */
#ifndef TURTLE_H
#define TURTLE_H

#include <stdbool.h>
#include <stdint.h>

#include "turtle_place.h"

typedef int32_t fix16;
#define FIX16(n) ((fix16)(n) * 65536)
/* Positions and distances are limited to +-TURTLE_LIMIT (25 screen
   widths), so pixel coordinates and line terms fit in 16 bits. A move
   that would end beyond it fails as a FENCE move does. */
#define TURTLE_LIMIT 8191

enum { TURTLE_WRAP, TURTLE_WINDOW, TURTLE_FENCE }; /* at the screen's edge */
enum { PM_PAINT, PM_ERASE, PM_REVERSE };            /* the pen: draws, erases, XORs */

/* the turtle: shape is the program's, for its sprite (0: its own turtle) */
struct turtle_state {
    fix16 x, y, h;
    bool pen, shown;
    uint8_t color;
    uint8_t shape;
    uint8_t pmode;
};
extern struct turtle_state turtle_cur; /* resident: a program with several
                                          turtles swaps others in */
extern uint8_t turtle_mode_now;        /* the edge mode (resident) */
/* the colour it draws in: 0 (the background) when erasing */
static inline uint8_t turtle_ink(void) { return turtle_cur.pmode == PM_ERASE ? 0 : turtle_cur.color; }

/* In TURTLE_BANK if it is defined. Moves draw a line when the pen is
   down; turtle_forward and turtle_setxy return false, without moving, if
   the move would leave the screen in FENCE mode or pass TURTLE_LIMIT. */
void turtle_init(void);        /* the screen cleared, home, pen down in colour 1, shown */
void turtle_clearscreen(void); /* cleared (TURTLE_CS_CLEANS) and home, no line drawn */
void turtle_clean(void);       /* the drawing cleared, the turtle stays */
bool turtle_home(void);        /* to 0,0, heading 0, drawing */
bool turtle_forward(fix16 dist); /* negative: back */
bool turtle_setxy(fix16 x, fix16 y);
void turtle_right(fix16 deg);  /* negative: left */
void turtle_setheading(fix16 deg);
fix16 turtle_x(void);
fix16 turtle_y(void);
fix16 turtle_heading(void);
void turtle_pen(bool down);
bool turtle_pendown(void);
void turtle_setcolor(uint8_t c);
uint8_t turtle_color(void);
void turtle_setpenmode(uint8_t m); /* PM_*; puts the pen down */
void turtle_show(bool shown);
bool turtle_shown(void);
void turtle_setmode(uint8_t mode); /* TURTLE_WRAP / WINDOW / FENCE */
uint8_t turtle_mode(void);
bool turtle_on_screen(void);   /* is the turtle's pixel on the screen? */
void turtle_screen_size(void); /* after gfx_set_mode: its new size */
/* s along the heading, as x and y parts, into TURTLE_XY (scaled) */
void turtle_aim_xy(fix16 s);
/* a turtle coordinate's pixel column or row (rounded) */
int16_t turtle_px(fix16 x);
int16_t turtle_py(fix16 y);
/* sin and cos of a fix16 angle in degrees, as fix16 in [-1, 1], exact
   at whole degrees; a product with b in [-1, 1] */
fix16 fix16_sin(fix16 deg);
fix16 fix16_cos(fix16 deg);
fix16 fix16_mul(fix16 a, fix16 b);
#if defined(TURTLE_XY_OWN)
extern fix16 turtle_xy[2];
#endif
#if defined(TURTLE_WO_OWN)
extern int16_t turtle_wox, turtle_woy;
#endif

/* Several turtles (turtle_many.c, in TURTLE_MANY_BANK): 1..TURTLE_COUNT,
   turtle n shown as sprite n (turtle_sprite.h). The engine works on the
   current one, turtle_cur; the others wait in TURTLE_MANY_BANK.
   turtles_reset: turtle 1 current; the others home, heading 0, pen down
   in colour 1, hidden; every shape blank. turtle_swap_in: turtle n
   current (the current one stored). turtle_slot: turtle n's stored state
   (not the current one's; from TURTLE_MANY_BANK only). turtles_home_all:
   every turtle home, heading 0, its sprite there (after a screen mode
   change: pens and shapes stay). */
#define TURTLE_COUNT 32
extern uint8_t turtle_num; /* the current turtle (resident) */
void turtles_reset(void);
void turtle_swap_in(uint8_t n);
struct turtle_state *turtle_slot(uint8_t n);
void turtles_home_all(void);

/* In TURTLE_LINES_BANK: a line from pixel (x0, y0), on the screen, to
   (x1, y1) past an edge, in colour c (XOR if gfx_xor), wrapped around
   the edges or clipped to them; and a trail, as the edge mode would
   draw it */
enum { LINE_WRAPPED, LINE_CLIPPED };
void turtle_edge_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c, uint8_t how);
void turtle_trail_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c);

#endif
