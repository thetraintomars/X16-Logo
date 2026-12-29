/* turtle_place.h — turtle's settings, from the program's turtle_config.h.
   Part of x16-kit (MIT licence; see README.md).

   Where the code goes:
     TURTLE_BANK        the engine's bank (turtle.c; resident if not
                        defined): call it from there or through FAR
                        wrappers
     TURTLE_LINES_BANK  the lines past the edges (turtle_lines.c;
                        default TURTLE_BANK); TURTLE_LINE names the way
                        the engine reaches them (default
                        turtle_edge_line, the same bank: a program that
                        puts them elsewhere gives a FAR wrapper)
   The program's hooks, each called by the engine at that moment (all
   nothing if not defined): X16 Logo's are its moving turtles, SETSCRUNCH,
   FILLED and the turtle's sprite (src/turtle_config.h):
     TURTLE_PULL()      before the position is read or changed (a turtle
                        the program moves by itself: its position first)
     TURTLE_PUSH()      after the position has changed
     TURTLE_NOTE()      after the pen, its colour or shown changed
     TURTLE_TURNED()    after the heading changed
     TURTLE_PLACE()     the turtle moved, turned or was shown: its
                        sprite's place (turtle_px, turtle_py)
     TURTLE_HIDE()      the turtle was hidden
     TURTLE_ON_DRAW()   before a move draws (Logo: shows the graphics)
     TURTLE_ON_POINT(x, y)  each place a move ends at, in pixels before
                        wrapping (Logo: FILLED's points)
     TURTLE_ON_EDGE()   the edge mode or the screen's size changed
     TURTLE_ON_INIT()   in turtle_init, before the screen is cleared
     TURTLE_CS_CLEANS   true if turtle_clearscreen clears the screen
                        (default 1; Logo: only for the first of several
                        turtles told at once)
     TURTLE_SCALED, TURTLE_SCALE_IN(), TURTLE_SCALE_OUT()  a scale for
                        positions (Logo: SETSCRUNCH): when TURTLE_SCALED
                        is true, the pair in TURTLE_XY is scaled from
                        turtle steps to screen units, and back
     TURTLE_XY          the pair (fix16[2]) the engine works aims and
                        positions in (default turtle_xy, its own)
     TURTLE_WOX, TURTLE_WOY  int16_t pixels WRAP has moved the turtle by
                        since the program last set them to 0 (default
                        its own turtle_wox, turtle_woy)
   And the program's own arithmetic, if it has some (else the kit's):
     TURTLE_SMOD32(a, b), TURTLE_SDIV32(a, b), TURTLE_UDIV16(a, b),
     TURTLE_UDIV32(a, b) (spr_turtle_image's heading / 10 degrees)

   The sprites (turtle_sprite.c, resident):
     SPR_VRAM_TURTLE, SPR_VRAM_TRIANGLE  VRAM for the turtle's 36 images
                        and the triangle's 18 (4608 and 2304 bytes,
                        32-byte aligned; defaults $18400 and $13100)
     SPR_VRAM_SHAPES_A, SPR_VRAM_SHAPES_B, SPR_SHAPES_IN_A  the shapes, 256
                        bytes each, in two places (256-byte aligned): the
                        first SPR_SHAPES_IN_A in A, the rest in B
                        (defaults $13A00, $19600, 9)
     SPR_NOTE(n, x, y, visible)  after each spr_set (Logo: WHEN [touching])
   Several turtles (turtle_many.c):
     TURTLE_MANY_BANK   its bank, with the stored turtles (resident if not
                        defined)
     TURTLE_ON_HOME_ALL()  before turtles_home_all moves them (Logo: the
                        moving turtles stopped) */
#ifndef TURTLE_PLACE_H
#define TURTLE_PLACE_H

#if defined(__has_include)
#if __has_include("turtle_config.h")
#include "turtle_config.h"
#endif
#endif

#if !defined(TURTLE_LINES_BANK) && defined(TURTLE_BANK)
#define TURTLE_LINES_BANK TURTLE_BANK
#endif
#if !defined(TURTLE_LINE)
#define TURTLE_LINE turtle_edge_line
#endif
#if !defined(TURTLE_PULL)
#define TURTLE_PULL() ((void)0)
#endif
#if !defined(TURTLE_PUSH)
#define TURTLE_PUSH() ((void)0)
#endif
#if !defined(TURTLE_NOTE)
#define TURTLE_NOTE() ((void)0)
#endif
#if !defined(TURTLE_TURNED)
#define TURTLE_TURNED() ((void)0)
#endif
#if !defined(TURTLE_PLACE)
#define TURTLE_PLACE() ((void)0)
#endif
#if !defined(TURTLE_HIDE)
#define TURTLE_HIDE() ((void)0)
#endif
#if !defined(TURTLE_ON_DRAW)
#define TURTLE_ON_DRAW() ((void)0)
#endif
#if !defined(TURTLE_ON_POINT)
#define TURTLE_ON_POINT(x, y) ((void)0)
#endif
#if !defined(TURTLE_ON_EDGE)
#define TURTLE_ON_EDGE() ((void)0)
#endif
#if !defined(TURTLE_ON_INIT)
#define TURTLE_ON_INIT() ((void)0)
#endif
#if !defined(TURTLE_CS_CLEANS)
#define TURTLE_CS_CLEANS 1
#endif
#if !defined(TURTLE_SCALED)
#define TURTLE_SCALED 0
#define TURTLE_SCALE_IN() ((void)0)
#define TURTLE_SCALE_OUT() ((void)0)
#endif
#if !defined(TURTLE_XY)
#define TURTLE_XY turtle_xy
#define TURTLE_XY_OWN 1
#endif
#if !defined(TURTLE_WOX)
#define TURTLE_WOX turtle_wox
#define TURTLE_WOY turtle_woy
#define TURTLE_WO_OWN 1
#endif

#if !defined(SPR_VRAM_TURTLE)
#define SPR_VRAM_TURTLE 0x18400UL
#endif
#if !defined(SPR_VRAM_TRIANGLE)
#define SPR_VRAM_TRIANGLE 0x13100UL
#endif
#if !defined(SPR_VRAM_SHAPES_A)
#define SPR_VRAM_SHAPES_A 0x13A00UL
#define SPR_VRAM_SHAPES_B 0x19600UL
#define SPR_SHAPES_IN_A 9
#endif
#if !defined(SPR_NOTE)
#define SPR_NOTE(n, x, y, visible) ((void)0)
#endif
#if !defined(TURTLE_ON_HOME_ALL)
#define TURTLE_ON_HOME_ALL() ((void)0)
#endif

#define TURTLE_STR_(x) #x
#define TURTLE_STR(x) TURTLE_STR_(x)
#define TURTLE_PRAGMA_(b)                                                     \
    _Pragma(TURTLE_STR(clang section text = TURTLE_STR(.bank##b.text) rodata = TURTLE_STR(.bank##b.rodata)))
#define TURTLE_PLACE_IN(b) TURTLE_PRAGMA_(b)
#define TURTLE_DATA_(b) __attribute__((section(TURTLE_STR(.bank##b.data.turtles))))
#define TURTLE_DATA(b) TURTLE_DATA_(b)

#endif
