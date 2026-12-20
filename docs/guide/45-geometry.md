# 45. Stretching, turning and 3D

The turtle knows how to turn itself, but sometimes you want to turn,
stretch or squash a whole drawing. This chapter does that three ways:
with SCRUNCH, which stretches everything the turtle draws; with a
little trigonometry, to turn a shape kept as a list of points; and by
adding a third coordinate, to draw solid objects in 3D.

## Stretching with SCRUNCH

`setscrunch` takes two numbers: how much to stretch the turtle's steps
across, and how much up and down. `setscrunch 2 1` makes every step
across twice as long, so a circle comes out as an oval:

```logo
to circle :size
repeat 36 [forward :size right 10]
end
```

```logo
clearscreen hideturtle
penup setxy -35 -40 pendown
circle 6
setscrunch 2 1
setpc 7 circle 6
setscrunch 1 0.5
setpc 5 circle 6
setscrunch 1 1
show scrunch
```
<!-- picture: scrunch -->

```text
[1 1]
```

The white circle is drawn plain, the yellow one twice as wide, the
green one half as tall. `scrunch` says what the stretch is, and
`setscrunch 1 1` puts it back to normal.

Positions are still counted in the turtle's own steps, so `pos` and
`towards` work as usual: it's only the screen that's stretched.

## Shapes as lists of points

To turn a shape yourself, keep it as a list of its corners. Here's an
arrow:

```logo
make "arrow [[0 220] [35 160] [14 160] [14 60] [-14 60] [-14 160] [-35 160]]

to outline :points
penup setpos last :points pendown
foreach :points [setpos ?]
end
```

`outline` goes to the last corner, then draws to each corner in turn,
which closes the shape. The arrow points straight up, starting 60
steps above the middle of the screen.

Turning a point round the middle of the screen by an angle is a
formula from trigonometry. A point x y turned clockwise by angle a
lands on:

- x × cos a + y × sin a, across
- y × cos a − x × sin a, up

```logo
to turn.point :p :angle
localmake "x first :p
localmake "y last :p
output list :x * (cos :angle) + :y * (sin :angle) :y * (cos :angle) - :x * (sin :angle)
end

to turn.shape :points :angle
output map [turn.point ? :angle] :points
end
```

The brackets round `(cos :angle)` matter. Without them, `cos :angle +
:y * ...` would work out the cosine of everything after it, because
COS takes the whole sum as its input. It's an easy mistake, and the
picture comes out wrong without any error.

```logo
hires hideturtle
setpc 1
for [a 0 330 30] [outline turn.shape :arrow :a]
```
<!-- picture: turned-arrows -->

Twelve arrows, turned 30 degrees apart round the middle of the screen,
like the hours on a clock. The same `turn.shape` could turn a map, a
graph or a whole drawing.

## Three dimensions

A point in 3D has a third number, z, for how far away it is. A cube
has eight corners, and twelve edges join them. The edges are listed
by corner number:

```logo
make "cube [[-1 -1 -1] [1 -1 -1] [1 1 -1] [-1 1 -1] [-1 -1 1] [1 -1 1] [1 1 1] [-1 1 1]]
make "cube.edges [[1 2] [2 3] [3 4] [4 1] [5 6] [6 7] [7 8] [8 5] [1 5] [2 6] [3 7] [4 8]]
```

To see a cube from an angle, turn its corners. Turning round the
up-and-down line (the y axis) is the same formula as before, but using
x and z; turning round the across line (the x axis) uses y and z:

```logo
to turn.y :p :a
output (list (first :p) * (cos :a) + (last :p) * (sin :a) item 2 :p (last :p) * (cos :a) - (first :p) * (sin :a))
end

to turn.x :p :a
output (list first :p (item 2 :p) * (cos :a) - (last :p) * (sin :a) (item 2 :p) * (sin :a) + (last :p) * (cos :a))
end
```

The screen is flat, so each 3D point has to become a 2D one. Things
further away look smaller, so x and y are shrunk more the bigger z is.
This is called *perspective*:

```logo
to flatten :p
localmake "near 400 / (400 + last :p)
output list (first :p) * :near (item 2 :p) * :near
end
```

Then `view` puts it all together: it makes the object bigger, turns
it both ways and flattens it. `wire` draws the edges between the
flattened corners:

```logo
to view :points :size :ay :ax
output map [flatten turn.x turn.y map [? * :size] ? :ay :ax] :points
end

to wire :flat :edges
foreach :edges [
  penup setpos item first ? :flat
  pendown setpos item last ? :flat
]
end
```

```logo
hires hideturtle
wire view :cube 100 30 20 :cube.edges
```
<!-- picture: cube -->

The front of the cube is bigger than the back, as it would look to
your eye.

### More objects

Any object made of corners and edges works the same way. A pyramid
has five corners:

```logo
make "pyramid [[-1 1 -1] [1 1 -1] [1 1 1] [-1 1 1] [0 -1 0]]
make "pyramid.edges [[1 2] [2 3] [3 4] [4 1] [1 5] [2 5] [3 5] [4 5]]
```

```logo
hires hideturtle setpc 3
wire view :pyramid 100 30 160 :pyramid.edges
```
<!-- picture: pyramid -->

The `160` turns the pyramid nearly upside down, so its point faces up:
the corners were written with the point at y = −1, below the base.

### Spinning

Draw in reverse mode, draw again to remove it, turn a little, and the
cube spins (chapter 41):

```logo norun
hires hideturtle penreverse
for [a 0 360 5] [
  localmake "flat view :cube 100 :a 20
  wire :flat :cube.edges
  wait 2
  wire :flat :cube.edges
]
penpaint
```

Each turn means working out 8 corners with several multiplications
each, so on the X16 it turns at a few frames a second. Keeping the
flattened corners in `flat` means they're worked out once for both
drawings.

## Things to try

- Use SCRUNCH to draw an oval running track: two straight lines and
  two half circles.
- Add a `scale.shape :points :factor` that makes a shape bigger or
  smaller, and draw the arrow growing as it turns.
- Make a house in 3D: a cube with a pyramid on top. You'll need to
  move the pyramid's corners up before joining the two lists.
- Change the 400 in `flatten` to 150, then to 2000. What happens to the
  cube?
