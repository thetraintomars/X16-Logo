# 12. Pictures

X16 Forth's own words, with X16 Logo's names and the inputs on the
stack. Pixels are counted from the top left, x across and y down, from
0. Colours are 0 to 255: 0 black, 1 white, 2 red, 3 cyan, 4 purple, 5
green, 6 blue, 7 yellow, 8 orange, 9 brown, 10 pink, 11 dark grey, 12
grey, 13 light green, 14 light blue, 15 light grey.

## The screen

### `LORES` `HIRES`
`LORES ( -- )` · `HIRES ( -- )`
320 by 240 pixels in 256 colours, with 5 rows of text under it; or 640
by 480 in 4 colours, 10 rows of text.

### `SETRES` `RES`
`SETRES ( n -- )` · `RES ( -- n )`
Sets or gives the picture's size: 0 text only, 1 LORES, 2 HIRES.

### `CLEAN`
`CLEAN ( -- )`
Clears the picture to black.

### `TEXTSCREEN` `SPLITSCREEN` `FULLSCREEN`
`TEXTSCREEN ( -- )` · `SPLITSCREEN ( -- )` · `FULLSCREEN ( -- )`
Text alone (80 by 60); the picture with text under it; the picture
alone (the text comes back at the next prompt).

## Drawing

### `SETPIXEL` `PIXEL`
`SETPIXEL ( x y colour -- )` · `PIXEL ( x y -- colour )`
Colours one pixel; says what colour one is.

```forth
lores clean
160 120 2 setpixel  160 120 pixel .  0 0 pixel .
```
```text
2 0
```

### `LINE`
`LINE ( x1 y1 x2 y2 colour -- )`
A straight line between two points.

```forth
0 0 99 99 7 line  50 50 pixel .
```
```text
7
```

### `FILLRECT`
`FILLRECT ( x1 y1 x2 y2 colour -- )`
A filled rectangle, the corners included.

```forth
10 10 20 20 5 fillrect  15 15 pixel .
```
```text
5
```

### `FILLPOLY`
`FILLPOLY ( addr n colour -- )`
A filled shape with n corners (up to 128), kept in memory as x y
pairs of cells.

```forth
create tri 200 , 10 , 300 , 100 , 200 , 100 ,
tri 3 4 fillpoly  220 80 pixel .
```
```text
4
```

### `FILLAT`
`FILLAT ( x y colour -- )`
Fills the area around a pixel, as far as its colour goes, like a
paint pot.

### `LABELAT`
`LABELAT ( addr u x y colour -- )`
Text in the picture, its bottom left corner at x y.

```forth
s" HELLO" 100 200 1 labelat
```

### `SETXOR`
`SETXOR ( flag -- )`
While true, SETPIXEL and LINE mix their colour in by exclusive or: a
line drawn twice takes itself away.

## Colours

### `SETPALETTE` `PALETTE`
`SETPALETTE ( n r g b -- )` · `PALETTE ( n -- r g b )`
Sets colour n's red, green and blue (0 to 100, per cent); gives them.
Every pixel of that colour changes at once.

```forth
14 100 50 0 setpalette  14 palette . . .
```
```text
0 53 100
```

### `SETHIRESCOLORS`
`SETHIRESCOLORS ( c0 c1 c2 c3 -- )`
Which of the 256 colours HIRES's four are.

### `SETDITHER`
`SETDITHER ( n -- )`
In HIRES, mixes two of the four colours in a pattern, for more shades.
