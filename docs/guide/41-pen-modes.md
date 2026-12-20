# 41. Drawing and undrawing

The pen has three ways of drawing, called *pen modes*. One of them,
reverse, can take a drawing away again without harming anything
underneath. That makes it the simplest way to move a shape across a
picture.

## The three pen modes

- `penpaint` (or `ppt`): the usual. Lines are drawn in the pen colour.
- `penerase` (or `pe`): lines are drawn in the background colour, which
  rubs out whatever they cross.
- `penreverse` (or `px`): each pixel the line crosses is *flipped*.
  Drawing the same line again flips it back.

Each one also puts the pen down. `penmode` says which is in use:

```logo
penreverse
show penmode
penpaint
show penmode
```

```text
reverse
paint
```

## Rubbing out leaves holes

Here's a background of coloured stripes to draw on:

```logo
to stripes
penpaint
for [i 0 7] [
  setpc 2 + :i
  penup setxy -160 -119 + 30 * :i pendown
  filled 2 + :i [setxy 159 -119 + 30 * :i setxy 159 -90 + 30 * :i setxy -160 -90 + 30 * :i setxy -160 -119 + 30 * :i]
]
end

to square :size
repeat 4 [forward :size right 90]
end
```

A square drawn in paint, then drawn again with `penerase` to rub it
out, leaves a square hole in the stripes:

```logo
clearscreen hideturtle stripes
penup setxy -100 -40 pendown
setpc 1 penpaint square 80
penerase square 80
```
<!-- picture: erase-hole -->

`penerase` doesn't know what was there before, so it can only paint
the background colour back.

## Reverse takes it away cleanly

In reverse mode, every pixel's colour number is mixed with the pen's
colour number. Doing the same mixing twice gets the original number
back, whatever it was. So drawing the same shape twice leaves the
picture exactly as it was:

```logo
clearscreen hideturtle stripes
penup setxy -100 -40 pendown
setpc 1 penreverse square 80
penup setxy 20 -40 pendown
square 80 square 80
```
<!-- picture: reverse-twice -->

The left square was drawn once. It shows up against every stripe,
though in different colours on different stripes, because the result
of the mixing depends on the colour underneath. The right square was
drawn twice, and it's gone without a trace.

## Moving a shape

Drawing, waiting, and drawing again is all it takes to move a shape
over a picture without spoiling it:

```logo
to show.square :size :wait
square :size
wait :wait
square :size
end

to spinner
penreverse
repeat 72 [show.square 80 2 right 5]
penpaint
end
```

```logo norun
clearscreen hideturtle stripes
penup home pendown setpc 1
spinner
```

The square turns in the middle of the stripes, and the stripes are
untouched when it's finished. (Try it on the X16: pictures in this
guide can't move.)

The wait is the time the square is on the screen. If it's too short,
the shape is hardly ever there and it flickers; longer is steadier but
slower.

## Patterns from reverse

If the shape *isn't* drawn a second time, every place where an odd
number of lines crossed stays coloured, and where an even number
crossed goes back to the background. Lots of overlapping shapes make
patterns you couldn't plan by hand:

```logo
clearscreen hideturtle
penreverse setpc 7
repeat 36 [square 100 right 10]
penpaint
```
<!-- picture: reverse-pattern -->

Compare it with the same squares drawn in paint (chapter 3's
spinning squares). There, the middle is a solid tangle of lines. Here,
where the lines pile up most, they mostly cancel out.

### Why the corners stay

Each line in reverse mode leaves out its first pixel. The line before
it ended on that pixel, and flipping it twice would make it vanish, so
every corner of every shape would have a hole. Leaving it out keeps
the corners. There's a price: going back along a line, as in `forward
50 back 50`, leaves its two end pixels behind, because each line skips
a different end. For undrawing, draw the same shape the same way.

## A rubber band

Drawing programs let you stretch a line from where you clicked to the
mouse before you fix it in place. That's reverse again: draw the line
to the mouse, wait, draw it again to take it away, and repeat with the
mouse's new position:

```logo norun
to rubber.band :from
penreverse
until [buttonp] [
  localmake "to mousepos
  penup setpos :from pendown setpos :to
  wait 1
  penup setpos :from pendown setpos :to
]
penpaint
penup setpos :from pendown setpos mousepos
end
```

```logo norun
clearscreen setpc 1
rubber.band [0 0]
```

Move the mouse and the line follows; click and it stays, drawn
properly in paint. (Chapter 19 showed MOUSEPOS and BUTTONP.)

## Which mode?

| You want | Mode |
|---|---|
| to draw | `penpaint` |
| to rub out, on a plain background | `penerase` |
| to show something for a moment and take it away again | `penreverse`, drawing it twice |
| patterns from overlapping shapes | `penreverse`, drawing once |

Reverse works in 640 by 480 too, mixing the four slots of chapter 39.

## Things to try

- Make `spinner` move the square across the screen as well as turning
  it.
- Draw `repeat 36 [square 100 right 10]` in reverse with different
  colours: `setpc 3`, `setpc 15`. Why do the patterns come out
  different colours?
- Change the rubber band to draw a circle whose size is the distance
  to the mouse (DISTANCE, chapter 8).
