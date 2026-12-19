# 8. Where is the turtle?

Until now you've told the turtle how to move: forward this far, turn
that much. You can also tell it *where* to go, like giving a point on a
map.

## The turtle's map

Every spot on the screen has two numbers, called its **coordinates**:

- **x** says how far right of the middle it is. Negative numbers are to
  the left.
- **y** says how far up from the middle it is. Negative numbers are
  below.

The middle of the screen is x 0, y 0. The screen goes from x -160 at
the left edge to 160 at the right, and from y -120 at the bottom to 120
at the top. (The edges join up: a turtle at x 160 is at the left edge
again, as you saw in chapter 2, so the axes below stop one step short.)

```logo
to axes
pu setxy -159 0 pd setxy 159 0
pu setxy 0 -119 pd setxy 0 119
pu setxy 130 4 pd label "x
pu setxy 4 110 pd label "y
pu home pd
end
```

```logo
cs
setpc 11
axes
setpc 1
```
<!-- picture: axes -->

![the x axis across the middle of the screen and the y axis up the middle](img/axes.png)

`pos` tells you where the turtle is, as a list of x and y. `xcor` and
`ycor` give one number each:

```logo
cs
show pos
fd 50 rt 90 fd 30
show pos
print xcor
print ycor
```

The turtle went up 50 and right 30, so it's at x 30, y 50.

## Going to a point

`setxy` sends the turtle straight to a point, drawing a line on the way
if its pen is down. It doesn't turn the turtle: it just slides there.

```logo
cs
setxy 60 60
setxy 60 -40
setxy -80 -40
setxy 0 0
```
<!-- picture: setxy -->

![a four-sided shape drawn by going to points](img/setxy.png)

That's how you draw a shape when you know where its corners are, like
joining the dots in a puzzle book. `setpos` does the same with a list:
`setpos [60 60]` is the same as `setxy 60 60`.

`setx` changes only x, so the turtle slides sideways, and `sety`
changes only y, so it slides up or down:

```logo
cs
setx 80
sety 80
setx 0
sety 0
```

## Jumping

Often you want to go somewhere without drawing. This procedure lifts
the pen, goes, and puts the pen down again:

```logo
to jump :x :y
pu
setxy :x :y
pd
end
```

With `jump` you can draw things all over the screen:

```logo
to square :size
repeat 4 [fd :size rt 90]
end
```

```logo
cs
jump -140 60 square 30
jump 100 60 square 30
jump -140 -80 square 30
jump 100 -80 square 30
jump -20 -20 square 40
jump 0 0
```
<!-- picture: corners -->

![a square near each corner of the screen and one in the middle](img/corners.png)

## Which way the turtle faces

The turtle's direction is called its **heading**. It's measured like a
compass: 0 is straight up, 90 is right, 180 is down and 270 is left.

```logo
cs
print heading
rt 45
print heading
```

`setheading` (`seth`) turns the turtle to face a direction, whichever
way it was facing before:

```logo
seth 90
fd 50
seth 180
fd 50
```

Compare it with `rt`: `rt 90` turns a quarter turn from wherever the
turtle faces, while `seth 90` always ends up facing right.

## Pointing at things

`towards` gives the heading that points at a place, and `distance`
says how far away it is. Together they send the turtle to a point the
ordinary way, by turning and walking:

```logo
cs
seth towards [80 60]
fd distance [80 60]
print pos
```

The turtle went 100 steps, the long side of a triangle 80 across and 60
up.

This draws a star of lines, each one starting from the middle and
pointing at a different spot round the edge:

```logo
to ray :x :y
home
seth towards list :x :y
fd distance list :x :y
end
```

```logo
cs
repeat 16 [ray repcount * 20 - 170 110]
repeat 16 [ray repcount * 20 - 170 -110]
```
<!-- picture: rays -->

![lines from the middle fanning out to the top and bottom of the screen](img/rays.png)

`list :x :y` makes the list `[x y]` from the two inputs.

## Drawing a graph

Coordinates are how graphs work. This draws a wave: as x goes from left
to right, y goes up and down. `sin` is a maths function that goes
smoothly between -1 and 1 as its input goes round a circle, from 0 to
360 degrees.

```logo
cs
setpc 11
axes
setpc 7
jump -160 0
repeat 64 [setxy repcount * 5 - 160 60 * sin repcount * 11.25]
```
<!-- picture: wave -->

![two waves drawn as a graph across the screen](img/wave.png)

Each time round, x moves 5 steps to the right, and y is 60 times the
`sin` of an angle that grows by 11.25 degrees. Over 64 steps that's
720 degrees, two full waves.

## Things to try

- Draw a big letter by going from point to point with `setxy`.
- Draw a picture on squared paper first, then write down the corners'
  coordinates and draw it with Logo.
- Write `box :x :y :size`, which draws a square with its corner at a
  point.
- Draw a clock face: 12 short lines round a circle. (Hint: `seth` to
  each hour's heading, then `pu fd 80 pd fd 10`.)
- Change the wave's 60 to make it taller, or the 11.25 to make more or
  fewer waves. What does `cos` instead of `sin` do?
