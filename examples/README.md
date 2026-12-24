# examples

Logo programs that show what X16 Logo can do, each checked against
UCBLogo 6.2.5.

Larger showpieces are in [demos/](../demos/README.md), and small
procedures to copy into your own programs in [utils/](../utils/README.md).

`guide/` holds the procedures from each chapter of the beginner's
guide, [Learning X16 Logo](../docs/guide/README.md), made from the
guide's text by `tools/check_guide.py`: `LOAD "examples/guide/05-inputs.lg`.

Teaching examples (Step 9: heavily commented, to read top to bottom).
In every game Q quits; at the end of a game, a key press tidies up
(tiles and drawing cleared, back to the text screen). The games share
some procedure names (`TICK`, `FINISH`, ...) and LOAD replaces a
procedure of the same name, so only the game loaded last can be played:
each game checks, and asks to be loaded again if another came after it.

- `noughts.lg` — noughts and crosses against the computer: `NOUGHTS`,
  or `(NOUGHTS "computer)` to let it start. Click a square or press 1-9.
  Shows arrays, lists of lists with FILTER and FOREACH, a perfect
  rule-based strategy (Newell and Simon's rules: about a second and a
  half a move on the X16, where minimax takes minutes; the board's
  lines are read as words like `X-O`), tiles for the board, the turtle for the pieces, and
  event-driven play with `WHEN [click]` and `WHEN [key]`.
  `check/noughts.lg` plays every possible game against it: it never
  loses (`tools/check_examples.sh`).

- `worm.lg` — steer a growing worm round a walled garden: `WORM`, arrow
  keys or W A S D. Shows tiles as the game's board and memory (`TILE`
  reads what is in a cell), a queue kept in two arrays used as a ring,
  one game step in a few lines, reading keys (with the rule that stops
  a worm reversing), and timing with `WHEN [every n]` (swapped for a
  faster handler as the worm grows). `check/worm.lg` plays a scripted
  game (`check/worm.expected`).

- `duel.lg` — two players, two ships, one sun: `DUEL`. Player 1 the
  arrow keys and X (or pad 1), player 2 J L I and K (or pad 2). Shows
  turtles that move by themselves (`SETVELOCITY`) with dotted trails,
  vectors as `[x y]` lists, Newton's gravity in five lines with a
  MEASURED time step (`TIMER`), game pads (`JOYSTICK`: buttons held)
  and keys (`WHEN [key]`: keys pressed), and hits with `WHEN
  [touching a b]`, and `FULLSCREEN` while a round is played (the score
  shows between rounds). `check/duel.lg` checks the orbits and a hit
  (`check/duel.expected`).

Showcases (documented, but for reading once you know the basics):

- `orbits.lg` — fly a spacecraft round a planet: `ORBITS`. Burn
  prograde, retrograde or radially (W S A D or the arrows), time warp
  (T). Three missions: raise your apoapsis, circularise, and a Hohmann
  transfer. The orbit is computed EXACTLY from its Keplerian elements,
  solving Kepler's equation by Newton's method, so it never drifts (the
  duel's step-by-step gravity creeps outwards); a burn turns position
  and velocity back into a new ellipse. 32-bit floats are plenty that
  way. `check/orbits.lg`: an exact round trip, no drift after 1000
  seconds, and all three missions flown by script.

- `duel2.lg` — the duel grown up: `DUEL2`. Each player picks one of six
  ships, each with a torpedo and a special paid from a recharging
  battery: Seeker (a missile that steers itself), Warden (a two-second
  shield), Mason (mines that creep after the enemy, and will catch
  their own layer), Phantom (cloaked and untouchable until it fires),
  Gale (a gravity push), Rift (a hyperspace jump, sun included).
  Player 1: arrows, X fire, Z special; player 2: J L I K, U special (or
  pads, button B for the special). Shows SETSPEED steering with SETH
  TOWARDS, DISTANCE, PUTSH shapes, one STRUCK procedure deciding
  every collision from a table of owners, and the batteries as bars of
  tiles along the top (tiles show in FULLSCREEN). `check/duel2.lg` triggers each
  special by script (`check/duel2.expected`).

Other examples:

- `tictactoe.lg` — unbeatable tic-tac-toe by minimax, after chapter 11 of
  Graham Hutton, *Programming in Haskell* (2nd ed., CUP 2016); an
  independent Logo version written from the chapter's description, not
  a transcription of its code. `tictactoe` to play (you are O). Correct, and
  identical to UCBLogo, but slow on the X16 as written: about 0.5 s per
  grid examined, so the first reply would take hours (see docs/NEXT.md).
- `tictactoe-fast.lg` — the same game with the chapter's exercises done
  for a strict language on a small machine: one board changed in place,
  every position's value remembered (19683-entry array), search stopped
  at the first win found. Picks the same moves as `tictactoe.lg`. On the
  X16 the first reply takes 2-3 minutes, the rest under a second.
  `fastplay` to play.
- `hof.lg` — `MYMAP MYMAP.SE MYFILTER MYFIND MYREDUCE`: the built-in
  `MAP MAP.SE FILTER FIND REDUCE` written in Logo as recursions on a
  list, with the Haskell definitions beside them, to read. Same results
  in UCBLogo.
- `sort.lg` — `MERGESORT`: the built-in `SORT` written in Logo, to read
  (as books on functional programming write their own versions of the
  built-in functions). Any Logo values (numbers, words, lists, arrays,
  mixed), or `(MERGESORT list test)` with your own before-test. Gives
  the same results in UCBLogo; about 30 times slower than `SORT`.
- `check/` — checks run by `tools/check_examples.sh` (fast vs plain
  moves; a scripted game against UCBLogo).
