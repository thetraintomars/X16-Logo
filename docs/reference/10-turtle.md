# 10. The turtle

Moving the turtle, its pen and colours. The screen is 320 by 240
with (0, 0) in the middle; heading 0 is up, 90 is right.

## Moving

### FORWARD, FD
`FORWARD steps`
Moves the turtle forward, drawing if the pen is down. A distance, and
a position given to SETXY or SETPOS, can be up to 8191 steps either
way. In WINDOW mode, where the turtle can leave the screen, a move
that would take it past 8191 gives `Turtle out of bounds` and leaves
it where it was.

```logo
fd 50
```

### BACK, BK
`BACK steps`
Moves the turtle backward.

```logo
bk 50
```

### RIGHT, RT
`RIGHT degrees`
Turns the turtle right. Any number of degrees works, as in UCBLogo:
`rt 370` turns as far as `rt 10`.

```logo
repeat 4 [fd 40 rt 90]
```

### LEFT, LT
`LEFT degrees`
Turns the turtle left.

```logo
repeat 3 [fd 40 lt 120]
```

### HOME
`HOME`
Back to the middle, heading up.

### SETXY
`SETXY x y`
Moves straight to the point, drawing if the pen is down.

```logo
setxy 30 40
print distance [0 0]
```
```text
50
```

### SETX, SETY
`SETX x` · `SETY y`
Changes just one of the turtle's coordinates.

### SETPOS
`SETPOS [x y]`
SETXY with the point as a list.

```logo
setpos [-20 10]
show pos
```
```text
[-20 10]
```

### SETHEADING, SETH
`SETHEADING degrees`
Points the turtle that way: 0 up, 90 right, 180 down. Any number
works: `seth 450` is `seth 90`.

```logo
seth 90
print heading
```
```text
90
```

### XCOR, YCOR, POS
`XCOR` · `YCOR` · `POS`
Where the turtle is.

```logo
cs
fd 50
show pos
print ycor
```
```text
[0 50]
50
```

### HEADING
`HEADING`
Which way the turtle points.

### TOWARDS
`TOWARDS [x y]` · `TOWARDS turtle`
The heading that points at the place or the turtle.

```logo
setxy 0 50
print towards [0 0]
```
```text
180
```

### DISTANCE
`DISTANCE [x y]` · `DISTANCE turtle`
How far away the place or the turtle is.

### ARC
`ARC degrees radius`
Draws part of a circle round the turtle, which stays put.
(Library.)

```logo
arc 360 40
```

## The screen

### CLEARSCREEN, CS
`CLEARSCREEN`
Clears the drawing and sends the turtle home.

### CLEAN
`CLEAN`
Clears the drawing, leaving the turtle where it is.

### WRAP, WINDOW, FENCE
`WRAP` · `WINDOW` · `FENCE`
What happens at the edge: WRAP comes back on the other side, WINDOW
carries on out of sight, and FENCE stops the turtle.

```logo
wrap
fd 300
```

### SETSCRUNCH, SCRUNCH
`SETSCRUNCH xscale yscale` · `SCRUNCH`
Stretches turtle steps on the screen: `setscrunch 2 1` draws twice
as wide.

```logo
show scrunch
```
```text
[1 1]
```

### LABEL
`LABEL text`
Writes text at the turtle, in the pen colour.

```logo
label [Merry Christmas]
```

## The pen

### PENUP, PU
`PENUP`
Lift the pen: the turtle moves without drawing.

### PENDOWN, PD
`PENDOWN`
Put the pen down to draw.

```logo
pu fd 20 pd fd 20
```

### PENDOWNP, PENDOWN?
`PENDOWNP`
TRUE if the pen is down.

### PENPAINT, PPT
`PENPAINT`
The usual pen, drawing in the pen colour.

### PENERASE, PE
`PENERASE`
Draws in the background colour, rubbing lines out.

### PENREVERSE, PX
`PENREVERSE`
Each pixel drawn is mixed with the pen colour, so drawing the same
shape again takes it away.

```logo
px
repeat 4 [fd 40 rt 90]
repeat 4 [fd 40 rt 90]
```

### PENMODE
`PENMODE`
Which pen: paint, erase or reverse.

```logo
ppt
print penmode
```
```text
paint
```

### PEN, SETPEN
`PEN` · `SETPEN list`
The whole pen as a list, and putting it back. (Library.)

```logo
make "p pen
pu setpc 4
setpen :p
```

## Colours

### SETPENCOLOR, SETPC
`SETPENCOLOR colour`
The pen colour, 0 to 255. 1 is white, 2 red, 5 green, 6 blue.

```logo
setpc 2
fd 40
```

### PENCOLOR, PC
`PENCOLOR`
The pen colour.

### SETBACKGROUND, SETBG
`SETBACKGROUND colour` · `SETBG [r g b]`
The background, as a colour number or red, green and blue in
percent. Drawings stay.

```logo
setbg [0 0 50]
```

### BACKGROUND, BG
`BACKGROUND`
The background colour.

### SETPALETTE
`SETPALETTE n [r g b]`
Changes colour n, in percent. Everything drawn in it changes at once,
which is how palette cycling works.

```logo
setpalette 9 [100 50 0]
setpc 9
fd 40
```

### PALETTE
`PALETTE n`
Colour n as red, green and blue in percent.

```logo
show palette 1
```
```text
[100 100 100]
```

## Filling

### FILL
`FILL`
Fills the area round the turtle in the pen colour, up to any line
of another colour.

```logo
repeat 4 [fd 40 rt 90]
pu rt 45 fd 10 pd
fill
```

### FILLED
`FILLED colour [instructions]`
Runs the instructions, then fills the shape the turtle went round.
(Library.)

```logo
filled 2 [repeat 3 [fd 50 rt 120]]
```
