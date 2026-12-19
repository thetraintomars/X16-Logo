# 6. Colour

The X16 can show 256 colours, each with a number from 0 to 255.

## The pen colour

`setpencolor`, or `setpc` for short, changes the colour the turtle draws
with:

```logo
cs
setpc 2
repeat 4 [fd 60 rt 90]
setpc 5
repeat 3 [fd 60 rt 120]
```

The first 16 colours are the easiest to remember:

| Number | Colour | | Number | Colour |
|---|---|---|---|---|
| 0 | black | | 8 | orange |
| 1 | white | | 9 | brown |
| 2 | red | | 10 | light red |
| 3 | cyan | | 11 | dark grey |
| 4 | purple | | 12 | grey |
| 5 | green | | 13 | light green |
| 6 | blue | | 14 | light blue |
| 7 | yellow | | 15 | light grey |

`pencolor` (`pc`) tells you the colour you're drawing with:

```logo
print pc
```

Colours 16 to 31 are greys, from black to white. The rest come in
families of hues, light and dark. This program shows all 256, in rows
of 16. Don't worry about how all of it works yet: type it in and look.
`make "colour 0` creates a **variable**, a named box holding a number,
and `make "colour :colour + 1` adds one to it after each square, so
each square gets the next colour. A later chapter says more about
variables.

```logo
to swatch
repeat 4 [fd 10 rt 90]
pu rt 45 fd 3 pd fill pu bk 3 lt 45 rt 90 fd 12 lt 90 pd
end

to swatches
ht cs
make "colour 0
repeat 16 [pu setxy -96 100 - 12 * repcount pd repeat 16 [setpc :colour swatch make "colour :colour + 1]]
end
```

```logo
swatches
```
<!-- picture: swatches -->

![all 256 colours in a 16 by 16 grid](img/swatches.png)

## Filling in

`fill` colours in the area the turtle is in, using the pen colour, up
to the lines around it. The turtle has to be inside the shape, so move
it in with the pen up first:

```logo
cs st
setpc 2
repeat 4 [fd 60 rt 90]
pu rt 45 fd 20 pd
fill
pu bk 20 lt 45 pd
```

`filled` draws and fills in one go. Give it the fill colour and the
instructions for drawing the shape. It fills the shape and draws the
outline in the pen colour:

```logo
cs
setpc 1
filled 7 [repeat 5 [fd 80 rt 144]]
```
<!-- picture: filled-star -->

![a yellow star with a white outline](img/filled-star.png)

Look at the middle: the pentagon where the lines cross stays empty.
The turtle's path goes round that part twice, and `filled` leaves
such parts unfilled. To fill it as well, use `fill` afterwards from
the middle.

## The background

`setbackground`, or `setbg`, changes the colour behind the drawing:

```logo
setbg 6
```

The whole background changes at once, and your drawing stays. `setbg
0` puts it back to black. `cs` clears the screen to the background
colour.

## Mixing your own colours

You can also give a colour as three numbers: how much red, green and
blue, each from 0 to 100. `[100 0 0]` is bright red, `[100 100 0]` is
red and green, which makes yellow, and `[50 0 50]` is a dark purple.

```logo
setbg [20 0 40]
```

Behind the scenes, `setbg` with a list changes colour 0 to the colour
you mix. `setpalette` does the same for any colour: this makes colour
2, normally red, a pink:

```logo
setpalette 2 [100 60 70]
setpalette 2 [53 0 0]
```

The second line puts it back. The X16 has 16 levels of each of red,
green and blue, so your numbers are rounded to the nearest level:
`palette 2` tells you the mix that's really used.

```logo
setbg 0
```

## Rainbow patterns

`random 16` picks a colour at random, so every drawing comes out
different:

```logo
to square :size
repeat 4 [fd :size rt 90]
end
```

```logo
cs
repeat 36 [setpc 1 + random 15 square 70 rt 10]
```
<!-- picture: random-squares -->

![36 squares in random colours, turned round a point](img/random-squares.png)

`1 + random 15` gives 1 to 15, so it never picks black, which would be
invisible on a black background.

Or step through colours in order with `repcount`:

```logo
cs
repeat 100 [setpc repcount fd repcount * 2 rt 89]
```
<!-- picture: colour-spiral -->

![a square spiral that changes colour as it grows](img/colour-spiral.png)

## Writing on the picture

`label` writes words where the turtle is, in the pen colour:

```logo
cs
setpc 7
label [My picture]
```

## Things to try

- Draw the house from chapter 4 with a red roof and a yellow door.
- Draw a traffic light: a dark grey rectangle with red, yellow and
  green circles in it.
- Make a night sky: a dark blue background with yellow stars.
- Write a procedure that draws a square, filled in a colour given as an
  input: `colorsquare 5` draws a green one.
- Put a label under a drawing, like a title.
