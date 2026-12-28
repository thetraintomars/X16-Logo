# turtle — turtle graphics for the Commander X16

**Status (2026-12-28): the plan Tim chose** (steps 1-3 in that order,
FILL after, motion later; Forth's numbers whole steps and degrees on
the stack, the engine keeping its fractions inside; one turtle in Forth
to start, TELL with the sprite step later). **Step 1 done:** the engine
and its lines are here, and X16 Logo builds from them (its settings and
hooks: `../../src/turtle_config.h`) with every test, picture checksum
and benchmark as before. Step 2 (the sprite) is next. MODULES.md item 9,
the last of phase 3's modules before sprites: X16 Logo's turtle, so that
X16 Forth draws with the same code (FORWARD, RIGHT, PENUP ...), and
anyone else can. Logo would build from it with every test, picture
checksum and benchmark as before, as with gfx, psg, fm, song and input.

## What X16 Logo had (before step 1)

| Part | Files | Bank | Tied to Logo by |
|---|---|---|---|
| The engine: fixed-point sin/cos (exact at whole degrees), position and heading in 16.16, moves with the pen, WRAP/WINDOW/FENCE, pen colour and modes (paint, erase, reverse: XOR) | `services/turtle.c`, `turtle.h` | 4 | nothing but hooks: below |
| Lines past an edge, wrapped (WRAP) or clipped (WINDOW); trails | `services/lines.c` | 17 | FILLED's outline reads Logo's evaluator stack |
| Several turtles (up to 32): their states, swapping one in | `services/turtles.c` | 14 | TELL's told list, ASK, WHO |
| The turtle's sprite: an image every 10 degrees (the triangle every 20, PUTSH shapes), placed as it moves | `hal/x16/sprite.c`, `assets/sprites/TURTLES.BIN` (`tools/make_sprites.py`) | resident, 5 | shapes as Logo lists |
| Turtles that move by themselves (SETSPEED, SETVELOCITY, trails), a 60 Hz task | `services/motion.c`, `motion_res.c`, `x16/motion.s` | 16, 5 | WHEN's events share its table |
| FILLED (polygon fill) | `turtle.c` poly_note, `prims/fill.c` | 4, 13 | the points are a Logo list on the heap |
| SETSCRUNCH | `prims/scrunch.c` | 20 | Logo's (aspect ratio) |
| FILL (flood fill) | `prims/fill.c` | 13 | pending work on Logo's evaluator stack (MODULES item 6) |

The engine calls out to Logo only through: the moving-turtle table
(`motion_pull`, `motion_push`, `motion_note`, `motion_aim`), SETSCRUNCH
(`scrunch_op`), FILLED (`poly_note`), showing the graphics screen
(`screen_set`), and the sprite (`spr_set`). Each can become a hook in
the program's `turtle_config.h`, as gfx's `GFX_ON_MODE` is.

## Proposed module, in steps

1. **x16-kit/turtle, step 1: one turtle.** The engine (turtle.c: the
   trigonometry, the moves, the edge modes, the pen modes) and the
   wrapped and clipped lines (lines.c), on x16-kit/gfx. The hooks above
   in `turtle_config.h`; a program that sets none gets one turtle that
   draws (no sprite, no motion). Its test: pictures drawn by the turtle
   (stars, spirals, WRAP and WINDOW across the edges, XOR) give the same
   checksums on a PC and in x16emu, as gfx's do.
2. **The sprite:** the turtle shown as a VERA sprite, with its images
   (TURTLES.BIN and make_sprites.py), and several turtles' states
   (turtles.c's swap), Logo's TELL staying Logo's.
3. **Forth's words** over steps 1 and 2: `FORWARD FD BACK BK RIGHT RT
   LEFT LT HOME SETXY SETX SETY SETHEADING SETH XCOR YCOR HEADING PENUP
   PU PENDOWN PD SETPENCOLOR SETPC PENCOLOR PENPAINT PENERASE PENREVERSE
   SHOWTURTLE ST HIDETURTLE HT CLEARSCREEN CS CLEAN WRAP WINDOW FENCE
   TOWARDS DISTANCE`, with Logo's names and the inputs on the stack.
4. **FILL** (MODULES item 6): the flood fill as a module of its own, its
   pending work on a stack the program gives it, for Logo and Forth.
5. **Later:** turtles that move by themselves (motion: useful to games,
   but it shares its table with Logo's WHEN), and sprites for their own
   sake (Forth's phase 3, after this).

## Questions

- Steps 1-3 in that order, with FILL after (step 4), and motion later?
- Forth's numbers: whole steps and degrees on the stack (`50 FORWARD
  90 RIGHT`), the engine keeping its 16.16 fractions inside, so a
  circle of 360 `1 FORWARD 1 RIGHT` closes as in Logo? Or fractions
  too (a fixed-point form, say `S>F`-like words, or tenths)?
- Several turtles in Forth (a `TELL ( n -- )` choosing the current
  one), or one turtle to start?

## The API (turtle.h; step 1)

| | |
|---|---|
| `turtle_init()`, `turtle_clearscreen()`, `turtle_clean()` | the start (screen cleared, home, pen down in colour 1); cleared and home; the drawing cleared |
| `turtle_forward(d)`, `turtle_right(a)`, `turtle_home()`, `turtle_setxy(x, y)`, `turtle_setheading(a)` | moves and turns, in 16.16 fixed point (`FIX16(n)`); a move returns false if FENCE (or the limit, +-8191) refuses it |
| `turtle_x()`, `turtle_y()`, `turtle_heading()` | where it is |
| `turtle_pen(down)`, `turtle_setcolor(c)`, `turtle_setpenmode(PM_PAINT / PM_ERASE / PM_REVERSE)`, `turtle_show(s)` | the pen and the turtle (shown is the program's, for its sprite: `TURTLE_PLACE`) |
| `turtle_setmode(TURTLE_WRAP / WINDOW / FENCE)`, `turtle_screen_size()` | at the edges; after `gfx_set_mode` |
| `turtle_px(x)`, `turtle_py(y)`, `turtle_aim_xy(s)`, `fix16_sin`, `fix16_cos`, `fix16_mul` | pixels, a move's parts, the trigonometry (exact at whole degrees) |
| `turtle_edge_line(...)`, `turtle_trail_line(...)` | the lines past the edges, wrapped or clipped (`TURTLE_LINES_BANK`) |
| `turtle_cur`, `turtle_mode_now` | the turtle's state (a program with several swaps others in) and the edge mode |

## Settings and hooks (turtle_config.h, optional)

`TURTLE_BANK`, `TURTLE_LINES_BANK` and `TURTLE_LINE` (where the code
goes, and how the engine reaches the lines); the hooks `TURTLE_PULL`,
`TURTLE_PUSH`, `TURTLE_NOTE`, `TURTLE_TURNED`, `TURTLE_PLACE`,
`TURTLE_HIDE`, `TURTLE_ON_DRAW`, `TURTLE_ON_POINT`, `TURTLE_ON_EDGE`,
`TURTLE_ON_INIT`, `TURTLE_CS_CLEANS`, a scale (`TURTLE_SCALED`,
`TURTLE_SCALE_IN`, `TURTLE_SCALE_OUT`, `TURTLE_XY`), the wrap offsets
(`TURTLE_WOX`, `TURTLE_WOY`), and the program's arithmetic
(`TURTLE_SMOD32`, `TURTLE_SDIV32`, `TURTLE_UDIV16`). `turtle_place.h`
says when each is called; a program that sets none gets one turtle that
draws. X16 Logo's are its moving turtles, SETSCRUNCH, FILLED and the
sprite, all macros, so the engine is as fast as before.

## Files

| File | What |
|---|---|
| `turtle.h`, `turtle_place.h` | the API; the settings and hooks |
| `turtle.c` | the engine (X16 and PC) |
| `turtle_lines.c` | the lines past the edges (X16 and PC) |
| `example/walk.c`, `example/drawings.h` | six pictures by the turtle (a star and a closed circle of 360 steps, a spiral with fractional turns, WRAP across every edge, WINDOW clipped and FENCE refusing, PENREVERSE twice and PENERASE, a flower in 640x480): each one's checksum and where the turtle ended |
| `test/test_turtle.c` | the same on a PC: both must print `example/tests/walk.expected` |
| `test.sh` | both (`make kit-test` in X16 Logo) |

Needs x16-kit/gfx.
