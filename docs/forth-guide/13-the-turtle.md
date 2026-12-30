# The turtle

The turtle is a way of drawing borrowed from Logo: instead of giving
coordinates, you steer a little triangle round the screen, and it draws
a line wherever it goes. It turns drawing into a series of moves, which
suits Forth's way of building words from smaller words very well.

## Moving

`FORWARD` ( n -- ) moves the turtle n steps the way it is facing,
drawing as it goes; `RIGHT` and `LEFT` ( degrees -- ) turn it on the
spot. The first turtle word turns the graphics on, with the turtle in
the middle facing up. Short names save typing: `FD BK RT LT`.

```forth
lores clean fullscreen
100 forward 90 right 50 forward
```

`HOME` puts it back in the middle, facing up, and `CLEAN` clears the
drawing without moving it. With its pen down the turtle draws on the
way home too, so to start a new picture, lift the pen first: a word
for that is worth having.

```forth
: new-picture ( -- )  penup home pendown clean ;
new-picture
50 forward 90 right 30 forward
xcor . ycor . heading .
```

```text
30 50 90
```

Unlike pixels, the turtle's y counts *up* from the middle of the screen
(0 0), as in mathematics; headings count clockwise from 0 at the top.

## Words for shapes

A square is four sides and four turns, so it is a loop. Making it a
word means it can be drawn any size:

```forth
: square ( size -- )  4 0 do dup forward 90 right loop drop ;
new-picture
80 square 60 square 40 square
```

Any regular shape is the same with a different number of sides; the
turns add up to a full circle, 360 degrees:

```forth
: polygon ( sides size -- )  swap dup 0 do over forward 360 over / right loop 2drop ;
new-picture
5 60 polygon 6 50 polygon 8 40 polygon
```

<!-- picture: forth-polygons -->

![A pentagon, a hexagon and an octagon](img/forth-polygons.png)

`POLYGON` keeps both numbers on the stack through the loop: `OVER`
copies the size for `FORWARD`, and `360 OVER /` works out the turn
from the number of sides.

## The pen

`PENUP` lifts the pen, so the turtle moves without drawing (as in
`NEW-PICTURE`); `PENDOWN` puts it back. `SETPENCOLOR` (or `SETPC`) (
colour -- ) picks its colour, from the same 256 colours as chapter 12:

```forth
: dashes ( n -- )  0 do 5 forward penup 5 forward pendown loop ;
new-picture penup 90 left 100 forward 180 right pendown
2 setpc 20 dashes
```

## Spirals

A square whose sides grow each time round is a spiral:

```forth
: spiral ( -- )  100 2 do i forward 91 right 2 +loop ;
new-picture 7 setpc spiral
```

<!-- picture: forth-spiral -->

![A yellow square spiral](img/forth-spiral.png)

The turn is 91, not 90: each square is turned a little from the last,
and the spiral twists.

## A tree

A tree is a trunk with two smaller trees at its top. That is a word
that uses itself (chapter 10's `RECURSE`), stopping when the branches
are small:

```forth
: tree ( size -- )
  dup 8 < if drop exit then
  dup forward
  30 left  dup 2 3 */ recurse
  60 right dup 2 3 */ recurse
  30 left  back ;
new-picture penup 0 -100 setxy pendown  5 setpc  60 tree
```

<!-- picture: forth-tree -->

![A green tree with branches dividing again and again](img/forth-tree.png)

`TREE` draws its trunk, turns left and draws a tree two thirds the size
(`2 3 */` multiplies by 2 and divides by 3), turns right and draws
another, then turns back and goes back down its trunk, so it ends where
it started, facing the same way. That's what lets each branch be a
whole tree. `SETXY` ( x y -- ) moves the turtle to a place, here lower
down so the tree fits, with the pen up so the way there isn't drawn.

## Many turtles

There are 32 turtles. `TELL` ( n -- ) picks which one the turtle words
move, and `WHO` says which it is. Each has its own place, heading and
pen:

```forth
2 tell who .
```

```text
2
```

```forth
1 tell who .
```

```text
1
```

`HIDETURTLE` (`HT`) and `SHOWTURTLE` (`ST`) hide and show the one being
told.

## Things to try

1. Draw a row of five squares with `PENUP` moves between them.
2. Write `CIRCLE` ( size -- ) as a polygon with 36 sides.
3. Change `SPIRAL`'s 91 to 89, 120 and 144. What happens?
4. Give `TREE` leaves: draw them in another colour when the size is
   below 12.
