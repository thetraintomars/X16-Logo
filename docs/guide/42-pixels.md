# 42. Pixels

The turtle is a good way to draw shapes, but sometimes you want to
colour single dots, or ask what colour a dot already is. This chapter
works with the screen's pixels directly: to plot graphs, grow
patterns from thousands of dots, draw a famous fractal, and let a
program look at its own drawing.

## Screen coordinates

The pixel commands use *screen* coordinates, not the turtle's. They
count from the top left corner, (0, 0). x goes from 0 to 319 across,
and y from 0 to 239, *downwards*:

| | turtle | screen |
|---|---|---|
| top left | −160 120 | 0 0 |
| middle | 0 0 | 160 120 |
| bottom right | 159 −119 | 319 239 |

So a turtle position x y is the screen pixel x + 160 and 120 − y. In
640 by 480 the screen runs 0 to 639 and 0 to 479.

## The commands

- `setpixel x y` colours one pixel in the pen colour.
  `(setpixel x y colour)` gives it a colour of its own.
- `pixel x y` outputs the colour of a pixel.
- `line x1 y1 x2 y2` draws a line between two pixels, and `(line x1
  y1 x2 y2 colour)` in a colour.
- `fillat x y` fills the area around a pixel, as `fill` does at the
  turtle, and `(fillat x y colour)` in a colour.

None of them moves the turtle. A pixel off the screen is left out
without any fuss.

```logo
clearscreen hideturtle
setpc 1
setpixel 10 10
(setpixel 12 10 5)
show pixel 10 10
show pixel 12 10
show pixel 14 10
```

```text
1
5
0
```

Colour 0 is the background, so `pixel` says 0 for anything not yet
drawn on. In 640 by 480, `pixel` gives the pixel's slot instead, 240
to 243 (chapter 39).

## A graph

Plotting a graph is a job for pixels: one dot for each x across the
screen. This draws a sine wave and its axes:

```logo
to axes
(line 0 120 319 120 15)
(line 160 0 160 239 15)
end

to plot.sine
for [x 0 319] [(setpixel :x 120 - 100 * sin 2 * (:x - 160) 7)]
end
```

```logo
clearscreen hideturtle
axes
plot.sine
```
<!-- picture: sine-plot -->

`setpixel` rounds the numbers, so they don't need to be whole. The `2
*` fits two whole waves across the screen.

## Thousands of dots

Here's a game with three corner points. Start anywhere. Over and over:
pick one of the corners at random, move halfway towards it, and put a
dot there:

```logo
to chaos :dots
localmake "corners [[160 10] [10 229] [309 229]]
localmake "x 160
localmake "y 120
repeat :dots [
  localmake "c pick :corners
  make "x (:x + first :c) / 2
  make "y (:y + last :c) / 2
  (setpixel :x :y 7)
]
end
```

```logo
clearscreen hideturtle
chaos 4000
```
<!-- picture: chaos -->

Random choices, yet the dots make the same pattern of triangles inside
triangles every time. It's called the Sierpinski triangle, and it's
the same shape chapter 10 could draw with recursion. (The single dot
away from the triangle is the very first one, before the dots found
the pattern.)

## The Mandelbrot set

The Mandelbrot set is a famous picture made from a sum repeated over
and over. For each point on the screen, the sum either stays small or
grows without end; the colour shows how quickly it grows. Here's the
sum for one point:

```logo
to mandel :cr :ci
localmake "zr 0
localmake "zi 0
localmake "n 0
while [and :n < 15 (:zr * :zr + :zi * :zi) < 4] [
  localmake "t :zr * :zr - :zi * :zi + :cr
  make "zi 2 * :zr * :zi + :ci
  make "zr :t
  make "n :n + 1
]
output :n
end
```

```logo
show mandel 0 0
show mandel 1 1
```

```text
15
2
```

15 means "still small after 15 rounds", so the point is in the set,
and is drawn black. Points that grow straight away (fewer than 3
rounds) are black too; the colours show the ones in between.
Working out all 76,800 pixels would take a long time in Logo, so this
draws one square of 4 by 4 pixels per point instead, 80 by 60 of
them:

```logo
to block :x :y :c
repeat 4 [(line :x :y + repcount - 1 :x + 3 :y + repcount - 1 :c)]
end

to mandelbrot
for [row 0 59] [
  for [col 0 79] [
    localmake "n mandel -2.2 + :col * 0.0375 -1.25 + :row * 0.0417
    block 4 * :col 4 * :row ifelse or :n = 15 :n < 3 [0] [:n]
  ]
]
end
```

```logo
clearscreen hideturtle
mandelbrot
```
<!-- picture: mandelbrot -->

Even so, it takes many minutes on the X16, with thousands of rounds of
arithmetic for each line of squares. Chapter 28's TIMEIT can tell you
how long one `mandel` takes, and so how long the whole picture will.

## Looking at the screen

`pixel` lets a program find out what's already drawn. Here grains of
sand fall from the top of the screen. Each grain falls while the pixel
below it is empty; if that's taken, it tries to slide down to the left
or the right; if it can't, it stops:

```logo
to fall :x :y
if :y = 239 [output list :x :y]
if 0 = pixel :x :y + 1 [output fall :x :y + 1]
if 0 = pixel :x - 1 :y + 1 [output fall :x - 1 :y + 1]
if 0 = pixel :x + 1 :y + 1 [output fall :x + 1 :y + 1]
output list :x :y
end

to sand :grains
repeat :grains [
  localmake "spot fall 158 + random 5 0
  (setpixel first :spot last :spot 8)
]
end
```

```logo
clearscreen hideturtle
sand 1500
```
<!-- picture: sand -->

No grain knows where the others are; each one just looks at the
pixels around it. The heap grows its slopes all by itself.

`fall` uses itself as the very last thing it does, with OUTPUT. Logo
then has nothing to come back to, so it doesn't need to remember where
it was, and it never runs out of room however far a grain falls.

## Things to try

- Plot `cos` on the same axes as `sin`, in another colour.
- Play the chaos game with four corners, or with five. Does a pattern
  appear?
- Zoom the Mandelbrot set: change the starting numbers (−2.2 and
  −1.25) and the steps (0.0375 and 0.0417) to look at a small part of
  the edge.
- Draw a line across the middle of the screen with a gap in it, and
  let the sand fall onto it.
