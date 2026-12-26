# 11. Turtles, motion and events

Up to 32 turtles, turtles that move by themselves, and WHEN, which
runs instructions when something happens.

## Several turtles

### TELL
`TELL turtle` · `TELL [turtles]`
Which turtles the turtle commands go to.

```logo
tell [1 2]
rt 45 fd 30
```

### WHO
`WHO`
The turtle or turtles told.

```logo
tell 3
print who
```
```text
3
```

### ASK
`ASK turtle [instructions]`
Runs the instructions for other turtles, then goes back to the
ones told. Outputs what they output.

```logo
ask 2 [home fd 40]
print ask 2 [ycor]
```
```text
40
```

### EACH
`EACH [instructions]`
Runs the instructions for each told turtle in turn; WHO is that
turtle.

```logo
tell [1 2 3 4]
each [seth 90 * who fd 30]
```

## Showing

### SHOWTURTLE, ST, HIDETURTLE, HT
`SHOWTURTLE` · `HIDETURTLE`
Show or hide the turtle. Drawing is faster with it hidden.

### SHOWNP, SHOWN?
`SHOWNP`
TRUE if the turtle is showing.

### SETSH
`SETSH "triangle` · `SETSH n`
The turtle's shape: the classic triangle, or shape 1 to 32 made
with PUTSH.

### PUTSH
`PUTSH n [rows]`
Makes shape n from 16 rows of 16 colours (0 is see-through).

### SHAPE, GETSH
`SHAPE` · `GETSH n`
The turtle's shape, and shape n's rows.

```logo
setsh "triangle
print shape
```
```text
triangle
```

### ATARI.SHAPE
`ATARI.SHAPE [numbers]` · `(ATARI.SHAPE [numbers] colour)`
Turns an Atari Logo shape into rows for PUTSH. (Library.)

## Moving by themselves

These are the `games` module, with tiles (section 12): LOGO.CFG
(section 14) can leave them out.

### SETSPEED, SETSP
`SETSPEED steps`
The told turtles move that many steps a second along their heading,
while the program does other things. 0 stops them.

```logo
setsp 30
wait 60
setsp 0
```

### SPEED
`SPEED`
The turtle's speed.

### SETVELOCITY
`SETVELOCITY [x y]`
Moves the turtles x steps a second right and y up, whatever their
heading.

```logo
setvelocity [20 -10]
```

### VELOCITY
`VELOCITY`
The turtle's velocity as `[x y]`.

### SETTRAIL
`SETTRAIL "lines` · `SETTRAIL [dots n]`
What a moving turtle with its pen down leaves: a line, or a dot
every n frames.

### LEAD
`LEAD turtle speed`
The heading for a shot of that speed to meet the moving turtle.
(Library.)

## Events

### WHEN
`WHEN [condition] [instructions]`
Runs the instructions each time the condition becomes true. The
conditions are:

- `[touching 1 2]`: turtle 1 meets 2.
- `[touching 1]`: turtle 1 meets any other.
- `[over 1 4]`: turtle 1 is over colour 4 (in 640 by 480, a slot:
  240 to 243, as PIXEL gives).
- `[edge 1]`: FENCE stopped turtle 1.
- `[ontile 1 2]`: turtle 1 goes onto tile 2.
- `[every 30]`: every 30 60ths of a second.
- `[click]`: the mouse button.
- `[key]`: a key is pressed.
- `[beat]`: each beat of the song.

```logo
when [every 60] [type "*]
wait 130
clearwhens
print "
```
```text
**
```

`WHEN [condition] []` removes one. Handlers run one at a time,
between instructions; STOP ends one.

### WHENS
`WHENS`
The WHENs set up, as a list.

```logo
when [every 30] [fd 1]
show whens
```
```text
[[[every 30] [fd 1]]]
```

### CLEARWHENS
`CLEARWHENS`
Removes every WHEN. So does the STOP key.

## Mouse and joysticks

### MOUSEPOS
`MOUSEPOS`
Where the mouse pointer is, in turtle steps.

### CLICKPOS
`CLICKPOS`
Where the mouse was last clicked.

### BUTTONP, BUTTON?
`BUTTONP`
TRUE while a mouse button is held.

### BUTTON
`BUTTON`
The button of the last click: 1 left, 2 right, 3 middle, or 0 if
there has been none since BUTTON was last used.

### JOYSTICK
`JOYSTICK n`
The buttons held on joystick n, such as `[up a]`. 0 is the
keyboard, 1 to 4 are controllers.

```logo
show joystick 0
```
```text
[]
```

### JOYSTICKP, JOYSTICK?
`JOYSTICKP n`
TRUE if joystick n is plugged in.
