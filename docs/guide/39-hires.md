# 39. 640 by 480

So far every picture has been on a screen 320 pixels wide and 240
high, with 256 colours to choose from. The X16 has a second graphics
mode with four times as many pixels: 640 by 480. The catch is colour:
only four colours can be on the screen at once. This chapter shows how
to use the sharper mode, how to choose its four colours, and when it's
worth it.

## Switching modes

`hires` switches to 640 by 480 and `lores` switches back. Each clears
the screen. (`setres 640` and `setres 320` do the same.) `res` tells
you which mode you're in: 640 or 320. A procedure that works in both
can check it, for example to find the edge of the screen:

```logo
to right.edge
output (res / 2) - 1
end
```

```logo
lores
print right.edge
hires
print right.edge
lores
```

```text
159
319
```

The turtle still starts in the middle, but now the screen runs from
−320 to 319 across and from −239 to 240 up and down. A turtle step is
still one pixel, so the same drawing comes out half the size it was:

```logo
hires
show pos
setxy 300 220
show pos
```

```text
[0 0]
[300 220]
```

The text area gets sharper too: 80 characters across and 60 lines
down instead of 40 by 30. That's handy for printing tables, or for
editing long procedures with EDIT.

## What the extra pixels are for

This procedure joins points on the two lines through the middle, a
pattern called curve stitching. The straight lines together make
curves:

```logo
to join :x1 :y1 :x2 :y2
penup setxy :x1 :y1 pendown setxy :x2 :y2
end

to stitch :size :n
for [i 0 :n] [
  localmake "a :i * :size / :n
  localmake "b :size - :a
  join :a 0 0 :b
  join (- :a) 0 0 :b
  join :a 0 0 (- :b)
  join (- :a) 0 0 (- :b)
]
end
```

Here it is at the usual size, 320 by 240:

```logo
lores hideturtle
stitch 115 40
```
<!-- picture: stitch-lores -->

The lines are so close together that they run into each other, and
the middle is a solid blob. Now the same pattern at 640 by 480, twice
as big so it fills the same part of the screen:

```logo
hires hideturtle
stitch 230 40
```
<!-- picture: stitch-hires -->

Every line can be seen. Fine detail like this (thin lines close
together, small writing, maps, graphs, line drawings) is what 640 by
480 is good at.

## The four colours

In 640 by 480 the screen has four colour slots. To begin with they
hold black, white, red and cyan, colours 0 to 3. `sethirescolors`
chooses which four colours go in the slots:

```logo norun
sethirescolors [0 1 6 7]
```

That gives black, white, blue and yellow.

Colour 0 is special. It's the background colour from chapter 6, so
whatever `setbg` chose shows in its slot, and `clearscreen` (and
`hires` itself) fills the screen with it. Keep 0 in the first slot,
and choose the background with `setbg`.

`setpc` takes any colour number, as always. A colour that's in a slot
is drawn as it is. Here the pattern is drawn in three colours on a
blue background, all of them in a slot:

```logo
to coloured.stitch :size :n
for [i 0 :n] [
  localmake "a :i * :size / :n
  localmake "b :size - :a
  setpc 1 join :a 0 0 :b
  setpc 7 join (- :a) 0 0 :b
  setpc 13 join :a 0 0 (- :b)
  setpc 7 join (- :a) 0 0 (- :b)
]
end
```

```logo
sethirescolors [0 1 7 13]
setbg 6
hires hideturtle
coloured.stitch 230 30
```
<!-- picture: stitch-colours -->

### Changing the slots changes the picture

The screen remembers which *slot* each pixel is in, not which colour.
So changing the slots recolours everything already drawn, instantly,
without drawing anything again:

```logo
sethirescolors [0 15 2 4]
```
<!-- picture: stitch-recoloured -->

White became light grey, yellow became red and green became purple.
The background stayed blue, because the first slot is still colour 0,
the background. `setbg` changes it just as instantly:

```logo
setbg 0
```
<!-- picture: stitch-black -->

Chapter 40 uses this trick for animation.

Because the screen keeps slots, `pixel` (chapter 42) tells you the
slot too: in 640 by 480 it gives 240 for the first slot, 241 for the
second, 242 and 243 for the third and fourth, not the colour you drew
with. `when [over ...]` (chapter 11) reads pixels the same way. It
works in reverse as well: in this mode `setpc 242` draws in the third
slot, solid, whatever colour is in it. Colours 240 to 243 get their
own colours back when you return to 320 by 240.

## Colours that aren't in a slot

A colour that isn't in a slot is made by mixing: the pixels are set
in a fine checkerboard of the nearest slot colours, which from a
distance looks like the colour you asked for. This is called
*dithering*. These squares are the 16 standard colours, drawn with
the starting slots of black, white, red and cyan:

```logo
to swatch :c
setpc :c
filled :c [repeat 4 [forward 60 right 90]]
end
```

```logo
sethirescolors [0 1 2 3]
setbg 0
hires hideturtle
for [c 0 15] [
  penup
  setxy -300 + 75 * remainder :c 8 ifelse :c < 8 [60] [-100]
  pendown
  swatch :c
]
```
<!-- picture: dither-swatches -->

The top row is colours 0 to 7 and the bottom row 8 to 15. Only 0 to 3
come out solid; the rest are mixtures. Dithering works best on large
areas. On a thin line it looks speckled, so for lines it's better to
choose slot colours.

`setdither "false` turns mixing off: each colour is then drawn as the
nearest slot colour instead. `setdither "true` turns it back on.

## Choosing a mode

| | 320 by 240 | 640 by 480 |
|---|---|---|
| Colours on the screen | 256 | 4 (others mixed) |
| Turtle area | −160 to 159, −119 to 120 | −320 to 319, −239 to 240 |
| Text | 40 by 30 | 80 by 60 |
| Turtle shapes shown | yes | no |
| Good for | colourful pictures, games, moving turtles | fine line drawings, graphs, maps, writing, editing |

Turtle shapes and moving turtles are sprites, which the X16 shows only
in 320 by 240. In 640 by 480 the turtles still move and draw, but you
can't see them.

## Things to try

- Draw `stitch` with fewer lines (`stitch 230 12`) and more (`stitch
  230 80`) in both modes. Where does 320 by 240 stop keeping up?
- Choose four colours for a night sky (a dark blue background, white,
  yellow and grey) and draw stars with the random stars from chapter 9,
  doubled in size.
- Draw chapter 10's tree in 640 by 480 with a bigger starting size and
  a smaller stop size. How many more twigs can you see?
