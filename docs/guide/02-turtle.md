# 2. Meet the turtle

Logo's best-known feature is the **turtle**: a small creature in the
middle of the screen that draws a line wherever it walks. You make
pictures by telling it where to walk.

## Forward and turning

Type:

```logo
forward 50
```

The screen changes: the top part is now for drawing, and your typing
moves down to a few lines at the bottom. The turtle walked 50 steps
upwards, in the direction it was facing, and drew a line behind it.

Now turn it:

```logo
right 90
forward 50
```

`right 90` turns the turtle 90 **degrees** to its right, a quarter of
a full turn. It doesn't move, it just faces a new way. Then `forward
50` walks in the new direction.

Two more sides finish a square:

```logo
right 90
forward 50
right 90
forward 50
```
<!-- picture: square-by-hand -->

![a square drawn by the turtle](img/square-by-hand.png)

Here are the turtle commands so far, with their short names. The short
names do the same thing and save typing:

| Command | Short | What it does |
|---|---|---|
| `forward 50` | `fd 50` | walk forwards 50 steps, drawing |
| `back 50` | `bk 50` | walk backwards 50 steps, drawing |
| `right 90` | `rt 90` | turn right 90 degrees |
| `left 90` | `lt 90` | turn left 90 degrees |

## Degrees

A full turn is 360 degrees. Half a turn is 180, a quarter is 90. Small
numbers make small turns:

| Turn | Degrees |
|---|---|
| a full turn | 360 |
| half a turn (face the other way) | 180 |
| a quarter turn (a square corner) | 90 |
| an eighth of a turn | 45 |

The turtle doesn't move when it turns, so `rt 360` leaves it exactly
as it was.

## Starting again

`clearscreen`, or `cs` for short, wipes the drawing and puts the turtle
back in the middle, facing up:

```logo
cs
```

`home` takes the turtle back to the middle without wiping anything. If
its pen is down it draws a line on the way.

## Lifting the pen

The turtle carries a pen. `penup` (`pu`) lifts it, so the turtle moves
without drawing; `pendown` (`pd`) puts it back down. This draws two
separate lines:

```logo
cs
fd 40
pu
fd 20
pd
fd 40
```

## Hiding the turtle

`hideturtle` (`ht`) makes the turtle invisible, which is nice when a
picture is finished. `showturtle` (`st`) brings it back. A hidden
turtle still draws when it moves.

## Several commands on one line

You can type several commands on one line. Logo does them from left to
right:

```logo
cs
fd 60 rt 90 fd 60 rt 90 fd 60 rt 90 fd 60 rt 90
```

That's the same square in one line. Here's a house, a square with a
triangle on top. The roof's corners are 120 degrees, because each
corner of a triangle with equal sides turns the turtle a third of the
way round:

```logo
cs
fd 60 rt 90 fd 60 rt 90 fd 60 rt 90 fd 60 rt 90
fd 60 rt 30 fd 60 rt 120 fd 60 rt 120
```
<!-- picture: house-by-hand -->

![a house: a square with a triangle on top](img/house-by-hand.png)

The `rt 30` points the turtle up the first slope of the roof. Try
leaving it out to see what happens.

## The screen

The drawing area is 320 steps wide and 240 high, with the turtle
starting in the middle. A turtle that walks off one edge comes back on
the opposite edge, like a video game character. Try:

```logo
cs
rt 30 fd 500
```

While you're typing, the bottom of the screen shows your last few
lines, which covers the bottom of the drawing. `fullscreen` (`fs`) uses
the whole screen for drawing (what you type still works, you just can't
see it), and `splitscreen` (`ss`) brings the typing lines back.
`textscreen` (`ts`) shows only text, for when you're not drawing.
`screenmode` tells you which of the three is showing.

The strip of typing lines is 5 rows high. `setsplit 12` makes it 12,
which helps when you're testing a program and want to see more of
what it prints; `setsplit 5` puts it back.

## Things to try

- Draw a rectangle twice as wide as it is tall.
- Draw a big letter L, then a T.
- Draw a staircase going up to the right.
- Draw the house with a door. (Hint: use `pu` and `pd` to move to where
  the door starts.)
- `cs fd 50 rt 90 fd 50 rt 90 fd 50` leaves out the last side of a
  square. Finish it with one command instead of two.
