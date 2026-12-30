# Pictures

Part 2 is about the X16 itself: its screen, its sound, its keys and
joysticks, its sprites and its SD card. X16 Forth has words for all of
them, mostly with the same names as X16 Logo's, so a reader who knows
one can find the other. This chapter draws: pixels, lines, rectangles
and shapes, in the X16's 256 colours.

## The graphics screen

`LORES` turns on the X16's 320 × 240 graphics screen, with a few lines
of text at the bottom for the prompt. Each point on it, a *pixel*, is
given by x (0 at the left to 319 at the right) and y (0 at the top to
239 at the bottom): y counts *down*, as on most computer screens.

`CLEAN` clears the picture to black, and `FULLSCREEN` hides the text
lines so the whole picture shows (`SPLITSCREEN` brings them back, and
`TEXTSCREEN` goes back to text only):

```forth
lores clean fullscreen
```

## Pixels

`SETPIXEL` ( x y colour -- ) colours one pixel, and `PIXEL` ( x y --
colour ) says what colour one is:

```forth
160 120 1 setpixel
160 120 pixel .
0 0 pixel .
```

```text
1
0
```

Colours are numbers from 0 to 255. The first sixteen are the X16's
basic colours: 0 black, 1 white, 2 red, 3 cyan, 4 purple, 5 green,
6 blue, 7 yellow, 8 orange, 9 brown, 10 pink, 11 dark grey, 12 grey,
13 light green, 14 light blue, 15 light grey. The rest are shades and
mixtures.

A loop of pixels makes a dotted line, and two make a pattern:

```forth
: dots ( y -- )  320 0 do i over 2 setpixel 4 +loop drop ;
: rows ( -- )  60 20 do i dots 8 +loop ;
rows
```

## Lines and rectangles

`LINE` ( x1 y1 x2 y2 colour -- ) draws a line between two points, and
`FILLRECT` ( x1 y1 x2 y2 colour -- ) a filled rectangle with those
corners:

```forth
clean
20 200 300 200 1 line
40 120 100 199 6 fillrect
130 90 190 199 2 fillrect
220 150 280 199 5 fillrect
```

<!-- picture: forth-bars -->

![Three bars standing on a white line](img/forth-bars.png)

A loop of lines makes a fan. Each line starts at the same corner and
ends a few pixels further along the bottom:

```forth
: fan ( -- )  320 0 do 0 0 i 239 i 16 / 1+ line 8 +loop ;
clean fan
```

<!-- picture: forth-fan -->

![Lines fanning out from the top left corner](img/forth-fan.png)

The colour `i 16 / 1+` changes every 16 pixels along, through colours
1 to 20.

## Shapes

`FILLPOLY` ( addr n colour -- ) fills a shape with n corners. The
corners are x y pairs in memory, one cell each, made with `CREATE` and
`,` (chapter 7):

```forth
create roof 60 , 120 , 160 , 40 , 260 , 120 ,
clean
roof 3 2 fillpoly
80 120 240 220 9 fillrect
140 160 180 220 0 fillrect
```

`FILLAT` ( x y colour -- ) fills the area around a pixel, as far as its
colour goes, like a paint pot: everything joined to that pixel that is
the same colour becomes the new one. Here it fills the black sky:

```forth
10 10 14 fillat
```

`LABELAT` ( addr len x y colour -- ) writes text on the picture, in the
X16's letters, the bottom left of the first letter at x y:

```forth
s" HOME" 140 235 1 labelat
```

<!-- picture: forth-house -->

![A house with a red roof under a light blue sky](img/forth-house.png)

## The palette

Each of the 256 colours can be changed. `SETPALETTE` ( n r g b -- )
sets colour n's red, green and blue, each from 0 to 100 (per cent), and
`PALETTE` ( n -- r g b ) reads them:

```forth
14 palette .s 2drop drop
14 100 60 0 setpalette
14 palette .s 2drop drop
```

```text
<3> 0 53 100
<3> 100 60 0
```

The sky is orange now, without drawing it again: every pixel of colour
14 changes at once. Changing the palette is how X16 programs make
sunsets, flashing lights and fades.

## XOR drawing

After `TRUE SETXOR`, `SETPIXEL` and `LINE` *mix* their colour into the
pixels instead of replacing them: drawing the same line twice takes it
away again, leaving the picture as it was. That's handy for something
that moves over a picture. `FALSE SETXOR` goes back to ordinary
drawing.

```forth
true setxor
0 100 319 100 7 line
0 100 319 100 7 line
false setxor
```

## 640 × 480

`HIRES` turns on the X16's high resolution screen, 640 × 480 pixels, in
4 colours at a time (`SETHIRESCOLORS` picks which), and `LORES` goes back.
The same drawing words work on both; `RES` says which is on (320 or
640).

```forth
res .
```

```text
320
```

## Things to try

1. Draw a border round the screen with four `LINE`s.
2. Fill the screen with stripes of every colour from 0 to 239, a row
   each, using `LINE` and the loop count for the colour.
3. Draw a sun with `FILLPOLY` (an eight-sided shape) and give it rays
   with `LINE`.
4. Make the house's window light up by changing a colour with
   `SETPALETTE` in a loop with `MS` between.
