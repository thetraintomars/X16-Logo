# Falling sand: Logo, Logo with Forth, Forth

Grains of sand fall one at a time from the top of the screen, each
drawn as it falls, pixel by pixel. A grain moves down if the pixel
below it is empty, else down and to the left, else down and to the
right; when it can't move, it stays. The same program three ways:

| File | Version | 10 grains (x16emu, real speed) |
|---|---|---|
| `sand1.lg` | 1: all Logo | 16.8 s |
| (to come) | 2: Logo decides, Forth falls (FORTHDEFINE) | |
| `sand3.fs` | 3: all Forth (FORTH.PRG) | 1.12 s (15x); 0.95 s (18x) with the grain's variables in the fast area (`FAST`) |

Each has `sand` (brown grains from near the middle) and `snow` (white
flakes from anywhere along the top). In Logo the change from sand to
snow is two inputs to `drop`; in Forth it is the same, but inside a
definition of stack words. Version 2 is meant to keep that kind of
change on the Logo side while Forth does the falling.

How the Forth time came down (2026-12-29): at first 1.69 s, only 10x,
as each PIXEL and SETPIXEL went from compiled code through the C
(about 110 us a call, most of the time). They now have a fast path in
assembly (forth/src/fx16.s) for the 320x240 screen, about 20 us a call.

## Snowfall: many flakes at once

`snowfall1.lg` (Logo) and `snowfall3.fs` (Forth): N flakes falling at
once, each moving one pixel a frame by the same rules; one that can't
move settles (its pixel stays as snow) and a new one starts along the
top, so N are always falling. The benchmark runs a number of frames
as fast as it can (no waiting for the screen's refresh), and the cost
of one flake's step is the difference between two runs, so starting
up doesn't count (x16emu, real speed, 2026-12-29):

| Version | One flake, one frame | vs Logo |
|---|---|---|
| Logo (`snowfall1.lg`) | 11.5 ms | 1x |
| Forth, places and variables in data space (as Forth inside Logo will have them) | 0.41 ms | 28x |
| Forth, the same in the fast area (`FAST`, FORTH.PRG only) | 0.29 ms | 40x |

So the flakes that can fall at once, at each frame rate:

| Frames a second | Logo | Forth (data space) | Forth (FAST) |
|---|---|---|---|
| 60 | 1 | 40 | 57 |
| 30 | 2-3 | 81 | 115 |
| 20 | 4 | 122 | 172 |
| 10 | 8 | 244 | 345 |

Forth inside Logo should be near the data space column if Logo calls
Forth once a frame (Forth moving every flake); calling it once per
flake would add Logo's own cost of a call to each. The 60 Hz tasks
(sound, the mouse) take a little of each frame too.
