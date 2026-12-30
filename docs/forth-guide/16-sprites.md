# Sprites and moving turtles

A *sprite* is a small picture the X16 shows on top of the screen,
anywhere, without drawing it into the picture underneath: moving one
doesn't disturb the background, and the X16 can move up to 128 of them
by itself. They are how games show their players, enemies and bullets.
The turtle of chapter 13 is a sprite too, and it can move by itself as
well.

## An image

A sprite shows an *image*: a block of pixels, each a colour number
(chapter 12), 0 meaning see-through. A 16 × 16 image is 256 bytes, row
by row from the top, each row 16 bytes after the last, so it can be
made in memory with `CREATE` and `ALLOT` (chapter 7), and a row filled
with one `FILL`.

This makes a round ball: a table gives each row's width, and each row
is a run of colour 7 that wide, in the middle of the image.

```forth
create ball 256 allot
create widths 6 c, 10 c, 12 c, 14 c, 14 c, 16 c, 16 c, 16 c,
              16 c, 16 c, 16 c, 14 c, 14 c, 12 c, 10 c, 6 c,
: ball-row ( y -- )  dup widths + c@  ( y w )
  16 over - 2/  rot 16 * + ball +  swap 7 fill ;
: make-ball ( -- )  ball 256 erase  16 0 do i ball-row loop ;
make-ball
```

`BALL-ROW` works out where the row's run starts: (16 − width) / 2
pixels in from the left. `2/` halves a number.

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

1. Make a second image, a square in another colour, and show it as
   sprite 5.
2. Start two balls bouncing at different speeds.
3. Write a loop that stops when sprite 2 hits sprite 3, then prints
   "caught!".
4. Give the moving turtle `2 SETTRAIL` and watch the dots.
