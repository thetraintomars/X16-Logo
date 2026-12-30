# Sprites and moving turtles

A *sprite* is a small picture the X16 shows on top of the screen,
anywhere, without drawing it into the picture underneath: moving one
doesn't disturb the background, and the X16 can move up to 128 of them
by itself. They are how games show their players, enemies and bullets.
The turtle of chapter 13 is a sprite too, and it can move by itself as
well.

## An image

A sprite shows an *image*: a small grid of pixels, each one a byte
holding a colour number (chapter 12). Colour 0 is special in a sprite:
it means *see-through*, so the picture behind shows there, and a round
ball doesn't come with a black square around it.

A 16 × 16 image is 256 bytes, kept row by row from the top: the first
16 bytes are the top row, left to right, the next 16 the row under it,
and so on. So the pixel x across and y down (both counting from 0) is
the byte

    image + y × 16 + x

Here is the ball this chapter makes, one character for each byte: `.`
for 0 (see-through) and `7` for yellow:

```text
.....777777.....     row 0: 6 wide, starting 5 in
...7777777777...     row 1: 10 wide, starting 3 in
..777777777777..
.77777777777777.
.77777777777777.
7777777777777777     row 5: all 16
7777777777777777
7777777777777777
7777777777777777
7777777777777777
7777777777777777
.77777777777777.
.77777777777777.
..777777777777..
...7777777777...
.....777777.....
```

Each row is one run of yellow, centred, so a row is described by its
width alone. The image is made in memory with `CREATE` and `ALLOT`
(chapter 7), a table `WIDTHS` holds the 16 widths, and `FILL` fills
each row's run:

```forth
create ball 256 allot
create widths 6 c, 10 c, 12 c, 14 c, 14 c, 16 c, 16 c, 16 c,
              16 c, 16 c, 16 c, 14 c, 14 c, 12 c, 10 c, 6 c,
: ball-row ( y -- )  dup widths + c@  ( y w )
  16 over - 2/  rot 16 * + ball +  swap 7 fill ;
: make-ball ( -- )  ball 256 erase  16 0 do i ball-row loop ;
make-ball
```

`MAKE-BALL` clears all 256 bytes to 0 (see-through) with `ERASE`, then
does each row. Follow `BALL-ROW` for row 1, whose width is 10:

| Words | Stack after | What happened |
|---|---|---|
| | `1` | the row, y |
| `dup widths + c@` | `1 10` | its width, from the table |
| `16 over - 2/` | `1 10 3` | where the run starts: (16 − 10) / 2; `2/` halves |
| `rot 16 * +` | `10 19` | y × 16 + 3: the run's first byte |
| `ball +` | `10 addr` | its address in `BALL` |
| `swap 7 fill` | | 10 bytes of colour 7 from there |

## Showing it

`SPRITE-LOAD` ( addr len -- image ) copies an image into the X16's video
memory and gives a number for it. `SPRITE` ( image w h n -- ) makes
sprite n (1 to 127) show that image, w × h pixels; `SPRITE-AT` ( x y n
-- ) puts it at a place on the screen (its top left pixel), and
`SPRITE-POS` ( n -- x y ) says where it is:

```forth
lores clean fullscreen
ball 256 sprite-load constant ball-image
ball-image 16 16 2 sprite
100 80 2 sprite-at
2 sprite-pos . .
```

```text
80 100
```

(The y came off first.) One image can be shown by many sprites:

```forth
ball-image 16 16 3 sprite  160 120 3 sprite-at
ball-image 16 16 4 sprite  220 160 4 sprite-at
```

<!-- picture: forth-sprites -->

![Three yellow balls](img/forth-sprites.png)

`SPRITE-HIDE` and `SPRITE-SHOW` ( n -- ) hide and show one;
`SPRITE-FLIP` turns its image round, `SPRITE-DEPTH` puts it in front
of or behind the picture.

## Many colours

A sprite can use all 256 colours, any pixel any colour. Working each
row out, as the ball did, gets hard for a picture with any detail, so
here is another way: draw the image as text, a row of characters at a
time, each character a pixel. A hex digit (chapter 8) is a colour
number from 0 to 15, the first 16 colours of the palette, and `.` is
see-through:

| Digit | Colour | Digit | Colour |
|---|---|---|---|
| `.` or `0` | see-through | `8` | orange |
| `1` | white | `9` | brown |
| `2` | red | `a` | light red |
| `3` | cyan | `b` | dark grey |
| `4` | purple | `c` | grey |
| `5` | green | `d` | light green |
| `6` | blue | `e` | light blue |
| `7` | yellow | `f` | light grey |

`COLOUR` turns a character into its colour number, and `ROW` turns a
string of 16 of them into row y of the image `BERRY`:

```forth
create berry 256 allot
: colour ( char -- c )
  dup [char] . = if drop 0 exit then
  dup [char] 9 > if [char] a - 10 + else [char] 0 - then ;
: row ( addr len y -- )
  16 * berry +  swap 0 do  over i + c@ colour  over i + c!  loop  2drop ;
```

Now the picture can be drawn by hand, and read as a picture, in the
program itself. A strawberry, red with yellow seeds, a light red shine
on its left, and green leaves:

```forth
s" .......55......." 0 row
s" ...555.55.555..." 1 row
s" ..555555555555.." 2 row
s" ..222255552222.." 3 row
s" .22a2222222272.." 4 row
s" .2a222722222222." 5 row
s" .2a222222272222." 6 row
s" .22227222222272." 7 row
s" .22222222722222." 8 row
s" ..222272222222.." 9 row
s" ..222222222722.." 10 row
s" ...2272222222..." 11 row
s" ....22222272...." 12 row
s" .....227222....." 13 row
s" ......2222......" 14 row
s" .......22......." 15 row
berry 256 sprite-load constant berry-image
berry-image 16 16 5 sprite
60 60 5 sprite-at
```

A key of its colours underneath, drawn into the picture with `FILLRECT`
(chapter 12), each colour big enough to see:

```forth
: swatch ( x colour -- )  >r  dup 200 rot 20 + 220  r> fillrect ;
20 2 swatch  50 10 swatch  80 7 swatch  110 5 swatch
```

(`>R` keeps the colour out of the way on the return stack, chapter 11,
while the corners are worked out.)

<!-- picture: forth-berry -->

![Three yellow balls, a strawberry, and a key of its colours](img/forth-berry.png)

To change the picture, change the text. Put the rows in a file with
`EDIT` (chapter 3), and `INCLUDE` draws it again.

## Other ways to make an image

An image is only 256 bytes, so anything that puts the right bytes in
memory makes one. Three more ways:

**Numbers.** `C,` stores bytes one at a time as a table is made, so
`CREATE DOT 0 C, 0 C, 7 C, 7 C, ...` with 64 numbers makes an 8 × 8
image (shown with `8 8` instead of `16 16`). That's how many programs
keep small images, but it's hard to see the picture in the numbers.

**From the screen.** Draw the image on the screen first, then copy it
pixel by pixel with `PIXEL` (chapter 12). You can draw it with the
drawing words, the turtle, or by hand with the mouse (chapter 15's
`PAINT`), in a 16 × 16 corner of the screen. `GRAB` copies the square
whose top left is at (x, y) into the image `GRABBED`:

```forth
create grabbed 256 allot
: grab ( x y -- )
  16 0 do  16 0 do
    over i + over j + pixel   grabbed j 16 * + i + c!
  loop loop  2drop ;
```

In the inner loop `I` counts across and `J`, the outer loop's count,
counts down. A blue square with a white middle, drawn and grabbed:

```forth
clean
0 0 15 15 6 fillrect
4 4 11 11 1 fillrect
0 0 grab
clean
grabbed 256 sprite-load constant box-image
box-image 16 16 6 sprite
120 40 6 sprite-at
grabbed 85 + c@ .
```

```text
1
```

The last line looks at the pixel 5 across and 5 down, byte 5 × 16 + 5
= 85: white, from the middle. `CLEAN` wiped the drawing, but the
sprite keeps its copy. The black
of the picture (colour 0) became see-through in the sprite, so draw on
a black background.

**From a file.** Keep an image in a file of its own, its 256 bytes as
they are. `WRITE-FILE` ( addr len fid -- ior ) and `READ-FILE` ( addr
len fid -- len2 ior ) write and read bytes, as `WRITE-LINE` and
`READ-LINE` do lines (chapter 17):

```forth
0 value fid
: save-image ( addr name-addr name-len -- )
  w/o create-file abort" Can't write it" to fid
  256 fid write-file abort" Can't write it"
  fid close-file drop ;
: load-image ( addr name-addr name-len -- )
  r/o open-file abort" Can't open it" to fid
  256 fid read-file abort" Can't read it" drop
  fid close-file drop ;
berry s" BERRY.BIN" save-image
create berry2 256 allot
berry2 s" BERRY.BIN" load-image
berry2 67 + c@ .
```

```text
10
```

Byte 67 (4 × 16 + 3: row 4, 3 across) is the strawberry's light red
shine, colour 10, back from the file.
A game can keep all its images in files like this and load them at the
start, and the files can be made anywhere: drawn in a paint program on
another computer, as long as each pixel is saved as one byte holding an
X16 colour number, then copied to the SD card.

## Moving by themselves

`SPRITE-VELOCITY` ( vx vy n -- ) sets a sprite moving: vx pixels a
second to the right and vy down (negative for left and up). The X16
moves it 60 times a second while your program gets on with other
things. What sprites do at the screen's edges is the same for all of
them: `SPRITE-WRAP` (come back on the other side, to start with),
`SPRITE-BOUNCE` (bounce off), `SPRITE-FENCE` (stop, still on the
screen) or `SPRITE-WINDOW` (go on, out of sight).

```forth
sprite-fence
200 0 2 sprite-velocity
2000 ms
2 sprite-stopped? .
2 sprite-pos drop .
```

```text
-1
303
```

The ball went right at 200 pixels a second until it reached the edge,
where `SPRITE-FENCE` stopped it with all 16 of its pixels still on the
320-pixel screen. A bouncing ball:

```forth norun
sprite-bounce
120 90 3 sprite-velocity
```

`0 0 n SPRITE-VELOCITY` stops it again.

## When sprites meet

`SPRITE-HIT` ( n -- m ) gives the first sprite whose box overlaps sprite
n's, or 0 if none; `SPRITE-OVERLAP?` ( a b -- flag ) asks about two:

```forth
3 4 sprite-overlap? .
210 155 3 sprite-at
3 4 sprite-overlap? .
3 sprite-hit .
```

```text
0
-1
4
```

In a game loop (chapter 15), testing `SPRITE-HIT` each time round tells
when the player has caught something, or been caught.

## Turtles that move

The turtle can move by itself too. `SETSPEED` ( n -- ) sets it going
n steps a second the way it faces, turning as it turns, and with its
pen down it leaves a trail; `0 SETSPEED` stops it. `SETVELOCITY` ( vx
vy -- ) moves it in a direction whatever its heading.

```forth norun
lores clean
40 setspeed
begin 30 right 500 ms key? until key drop
0 setspeed
```

The turtle drives round in circles, turning every half second, until a
key is pressed. `SETTRAIL` ( n -- ) changes what it leaves behind: 0 a
line, or 1 to 255 a dot every n frames, so the gaps show its speed.

## Things to try

1. Draw an image of your own as rows of text, and show it as sprite 7.
2. Make a second ball in another colour by changing `BALL-ROW`'s 7, and
   show it as sprite 8.
3. Start two balls bouncing at different speeds.
4. Write a loop that stops when sprite 2 hits sprite 3, then prints
   "caught!".
5. Give the moving turtle `2 SETTRAIL` and watch the dots.
