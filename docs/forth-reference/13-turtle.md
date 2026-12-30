# 13. The turtle

X16 Forth's own: X16 Logo's turtle, with its names, in whole steps and
degrees. The turtle starts in the middle, facing up; x goes right and
y up from the middle, as in Logo. The first turtle word turns on LORES
if no picture is on. Up to 32 turtles, each a sprite.

## Moving

### `FORWARD` `FD` `BACK` `BK`
`FORWARD ( n -- )` · `BACK ( n -- )`
Moves n steps the way it faces, or back, drawing if its pen is down.

### `RIGHT` `RT` `LEFT` `LT`
`RIGHT ( degrees -- )` · `LEFT ( degrees -- )`
Turns.

```forth
: box ( -- )  4 0 do 50 fd 90 rt loop ;
lores clean home box heading .
```
```text
0
```

### `HOME`
`HOME ( -- )`
Back to the middle, facing up.

### `SETXY` `SETX` `SETY`
`SETXY ( x y -- )` · `SETX ( x -- )` · `SETY ( y -- )`
Moves straight to a place.

### `SETHEADING` `SETH`
`SETHEADING ( degrees -- )`
Faces a direction: 0 up, 90 right.

### `XCOR` `YCOR` `POS` `HEADING`
`XCOR ( -- x )` · `YCOR ( -- y )` · `POS ( -- x y )` · `HEADING ( -- degrees )`
Where it is, and which way it faces.

```forth
home 30 40 setxy pos . .  90 seth 10 fd xcor .
```
```text
40 30 40
```

### `TOWARDS` `DISTANCE`
`TOWARDS ( x y -- degrees )` · `DISTANCE ( x y -- n )`
The heading towards a place; how far it is.

```forth
home 100 0 towards .  30 40 distance .
```
```text
90 50
```

### `WRAP` `WINDOW` `FENCE`
`WRAP ( -- )` · `WINDOW ( -- )` · `FENCE ( -- )`
At the screen's edge: come back on the other side; go on out of sight;
stop with an error ("Turtle out of bounds").

## The pen

### `PENUP` `PU` `PENDOWN` `PD` `PENDOWN?`
`PENUP ( -- )` · `PENDOWN ( -- )` · `PENDOWN? ( -- flag )`
Lift the pen, put it down; is it down?

### `SETPENCOLOR` `SETPC` `PENCOLOR`
`SETPENCOLOR ( colour -- )` · `PENCOLOR ( -- colour )`
The pen's colour.

```forth
3 setpc pencolor .
```
```text
3
```

### `PENPAINT` `PENERASE` `PENREVERSE`
`PENPAINT ( -- )` · `PENERASE ( -- )` · `PENREVERSE ( -- )`
The pen draws; rubs out (draws black); turns what it draws over
(exclusive or: drawing twice takes it away).

### `CLEARSCREEN` `CS`
`CLEARSCREEN ( -- )`
Clears the picture and sends the turtle home.

## Showing it

### `SHOWTURTLE` `ST` `HIDETURTLE` `HT` `SHOWN?`
`SHOWTURTLE ( -- )` · `HIDETURTLE ( -- )` · `SHOWN? ( -- flag )`
Show it, hide it (drawing is faster hidden); is it shown?

### `SETSHAPE` `SETSH` `SHAPE`
`SETSHAPE ( s -- )` · `SHAPE ( -- s )`
Its shape: 0 the turtle, 33 a triangle, 1 to 32 shapes of your own.

### `PUTSH` `GETSH`
`PUTSH ( addr s -- )` · `GETSH ( addr s -- )`
Store shape s from 256 bytes at addr (16 rows of 16 colours, 0
see-through); copy it out.

## Filling and writing

### `FLOOD`
`FLOOD ( -- )`
Fills the area the turtle is in with its pen colour (Logo's FILL).

### `FILLED`
`FILLED ( colour xt -- )`
Runs the word xt, then fills the shape the turtle's moves made in
colour, outlined in the pen colour. (Here the square's middle, 20 steps
right of home and 20 up, is pixel 180, 100.)

```forth
: square ( -- )  4 0 do 40 fd 90 rt loop ;
home 7 ' square filled  180 100 pixel .
```
```text
7
```

### `LABEL`
`LABEL ( addr u -- )`
Writes text at the turtle, in its pen colour.

## Many turtles

### `TELL` `WHO`
`TELL ( n -- )` · `WHO ( -- n )`
Which turtle (1 to 32) the turtle words move.

```forth
2 tell who .  1 tell
```
```text
2
```

## Turtles that move by themselves

### `SETSPEED` `SPEED`
`SETSPEED ( n -- )` · `SPEED ( -- n )`
Moves n steps a second the way it faces, by itself, turning as it
turns; 0 stops it.

### `SETVELOCITY` `VELOCITY`
`SETVELOCITY ( vx vy -- )` · `VELOCITY ( -- vx vy )`
Moves vx steps a second right and vy up, whatever its heading.

### `SETTRAIL`
`SETTRAIL ( n -- )`
What a moving turtle leaves with its pen down: 0 a line, or 1 to 255 a
dot every n frames (sixtieths of a second).
