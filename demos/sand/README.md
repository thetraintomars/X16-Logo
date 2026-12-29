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
