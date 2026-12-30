# Falling sand: Logo, Logo with Forth, Forth

Grains of sand fall one at a time from the top of the screen, each
drawn as it falls, pixel by pixel. A grain moves down if the pixel
below it is empty, else down and to the left, else down and to the
right; when it can't move, it stays. The same program three ways:

| File | Version | 10 grains (x16emu, real speed) |
|---|---|---|
| `sand1.lg` | 1: all Logo | 16.1 s |
| `sand2.lg` + `sand2.fs` | 2: Logo decides, Forth falls (Logo with Forth inside: FORTHLOAD, FORTHDEFINE) | 0.75 s (21x) |
| `sand3.fs` | 3: all Forth (FORTH.PRG) | 0.66 s (24x) |

The times are the difference between 10 grains and none (2026-12-30),
so starting up and loading don't count; sand1 and sand2 ran in the same
Logo, so their grains fall from the same places. (The first figures,
2026-12-29, were whole runs: 16.8 s for sand1, 1.12 s for sand3, 0.95 s
with its variables in FORTH.PRG's fast area.)

Each has `sand` (brown grains from near the middle) and `snow` (white
flakes from anywhere along the top). In Logo the change from sand to
snow is two inputs to `drop`; in Forth it is the same, but inside a
definition of stack words. Version 2 keeps that kind of change on the
Logo side while Forth does the falling: sand2.fs's `fall x colour` is
sand3.fs's falling, and sand2.lg decides the rest:

```logo
to setup
forthload "sand2.fs
forthdefine "fall 2   ; fall x colour
end

to sand :grains
repeat :grains [fall 158 + random 5 8]
end
```

Run `setup`, then `sand 20` or `snow 20` (with FULLSCREEN the pile at
the bottom isn't under the text). Version 2 costs a little over version
3 for Logo's calls (each about 0.7 ms) and Forth's data stack, which
inside Logo is in ordinary RAM rather than zero page.

How the Forth time came down (2026-12-29): at first 1.69 s, only 10x,
as each PIXEL and SETPIXEL went from compiled code through the C
(about 110 us a call, most of the time). They now have a fast path in
assembly (forth/src/fx16.s) for the 320x240 screen, about 20 us a call.

## Snowfall: many flakes at once

`snowfall1.lg` (Logo), `snowfall2.lg` (Logo with Forth) and
`snowfall3.fs` (Forth): N flakes falling at once, each moving one pixel
a frame by the same rules; one that can't
move settles (its pixel stays as snow) and a new one starts along the
top, so N are always falling. The benchmark runs a number of frames
as fast as it can (no waiting for the screen's refresh), and the cost
of one flake's step is the difference between two runs, so starting
up doesn't count (x16emu, real speed, 2026-12-29; version 2
2026-12-30):

| Version | One flake, one frame | vs Logo |
|---|---|---|
| Logo (`snowfall1.lg`) | 11.5 ms | 1x |
| Logo decides, Forth moves (`snowfall2.lg` + `snowfall2.fs`, Logo with Forth inside; 40 flakes) | 0.49 ms | 23x |
| Forth, places and variables in data space (`snowfall3.fs`) | 0.41 ms | 28x |
| Forth, the same in the fast area (`FAST`, FORTH.PRG only) | 0.29 ms | 40x |

So the flakes that can fall at once, at each frame rate:

| Frames a second | Logo | Logo + Forth | Forth (data space) | Forth (FAST) |
|---|---|---|---|---|
| 60 | 1 | 34 | 40 | 57 |
| 30 | 2-3 | 68 | 81 | 115 |
| 20 | 4 | 102 | 122 | 172 |
| 10 | 8 | 204 | 244 | 345 |

In version 2 Logo calls Forth once a frame: `frame` moves every flake
and outputs how many settled, and Logo starts each of those again,
choosing where and in what colour (`settled j` says which flake):

```logo
to snowfall :n :frames
repeat :n [start repcount random 320 random 100 1]
repeat :frames [
  repeat frame :n [start settled repcount random 320 0 1]
]
end
```

Calling Forth once a flake instead would add Logo's cost of a call
(about 0.7 ms) to each. The 60 Hz tasks (sound, the mouse) take a
little of each frame too.
