# 12. Pixels, tiles and the screen

Drawing without a turtle, tiles over the drawing, the 640 by 480
mode, and screen layouts. Pixel commands count from (0, 0) at the
top left of the screen.

## Pixels

### SETPIXEL
`SETPIXEL x y` · `(SETPIXEL x y colour)`
Colours one pixel, in the pen colour or the colour given.

```logo
(setpixel 10 10 5)
print pixel 10 10
```
```text
5
```

### PIXEL
`PIXEL x y`
The colour of the pixel. In 640 by 480, its slot instead: 240 to 243
for the four SETHIRESCOLORS colours.

### LINE
`LINE x1 y1 x2 y2` · `(LINE x1 y1 x2 y2 colour)`
Draws a straight line between two pixels.

```logo
(line 0 0 319 239 2)
```

### FILLAT
`FILLAT x y` · `(FILLAT x y colour)`
Fills the area round the pixel, as FILL does for the turtle.

## Tiles

Tiles are the `games` module, with turtles that move by themselves
(section 11): LOGO.CFG (section 14) can leave them out.

### DEFTILE
`DEFTILE n [rows]`
Makes tile n, 1 to 32, from eight rows of 8 pixels: pictures such
as `..XX..XX`, or numbers 0 to 255, in decimal (`60`), hex after `$`
(`$3C`) or binary after `%` (`%00111100`).

```logo
deftile 1 [
  ...X....
  .X.X.X..
  ..XXX...
  XXXXXXX.
  ..XXX...
  .X.X.X..
  ...X....
  ........
]
```

### SETTILE
`SETTILE [col row] n` · `(SETTILE [col row] n fg bg)`
Puts tile n in a cell of the 40 by 25 grid over the drawing, with
colours 0 to 15 (0 is see-through). Tile 0 empties the cell.

```logo
settile [3 4] 1
print tile [3 4]
```
```text
1
```

### TILE
`TILE [col row]`
Which tile is in the cell.

### CLEARTILES
`CLEARTILES`
Empties every cell.

## 640 by 480

This mode is the `hires` module: LOGO.CFG (section 14) can leave it
out, and the screen is then always 320 by 240.

### HIRES, LORES
`HIRES` · `LORES`
Switch to 640 by 480 with 4 colours, or back to 320 by 240.

### SETRES
`SETRES 640` · `SETRES 320`
The same as HIRES and LORES.

### RES
`RES`
320 or 640, so `setres res` keeps the mode.

```logo
print res
```
```text
320
```

### SETHIRESCOLORS
`SETHIRESCOLORS [c1 c2 c3 c4]`
The four colours 640 by 480 uses. Others are drawn as dither
patterns of these.

```logo
sethirescolors [0 1 2 6]
```

### SETDITHER
`SETDITHER "true` · `SETDITHER "false`
In 640 by 480, mix colours from patterns, or use the nearest.

## Screen layouts

### TEXTSCREEN, TS
`TEXTSCREEN`
Text only.

### SPLITSCREEN, SS
`SPLITSCREEN`
Drawing above, a few lines of text below. The first turtle command
does this.

### SETSPLIT
`SETSPLIT rows`
How many rows of text SPLITSCREEN keeps under the drawing, 1 to 29.
It starts at 5. In 640 by 480 the strip has twice as many. (Ours.)

```logo
setsplit 12
splitscreen
show cursor
setsplit 5
```
```text
[0 11]
```

### FULLSCREEN, FS
`FULLSCREEN`
Drawing only. The first key typed brings the text back.

### SCREENMODE
`SCREENMODE`
Which layout: textscreen, splitscreen or fullscreen.

```logo
splitscreen
print screenmode
```
```text
splitscreen
```
