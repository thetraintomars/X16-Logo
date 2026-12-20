# 46. Animation

Animation is a picture that changes often enough to look like it's
moving. Part 5 has shown several ways to make things change: moving
turtles, drawing and undrawing, changing colours, swapping shapes.
This chapter puts them together, adds gravity and bouncing, keeps the
timing steady, and adds sound that fits the movement.

## Two ways to move things

| | Moving turtles (chapter 11) | Drawing and undrawing (chapter 41) |
|---|---|---|
| What moves | a turtle's shape, 16 by 16 | any drawing |
| How | SETSPEED, SETVELOCITY, or SETPOS each frame | draw in reverse, wait, draw again |
| Spoils the picture behind? | no, it floats above | no, in reverse mode |
| Cost | almost nothing: the X16 moves it | every line, twice a frame |
| In 640 by 480 | not shown | works |

Turtles are the cheap, smooth way, and the one games mostly use.
Drawing is for things bigger than a turtle, or for 640 by 480.

## Frames

Each change is a *frame*, and `wait` sets how long a frame lasts, in
sixtieths of a second. `wait 2` between frames gives 30 frames a
second, which looks smooth; `wait 6` gives 10, which looks jerky. But
the instructions for each frame take time too, so a slow frame plus
`wait 2` is slower than 30 a second. Chapter 28's TIMEIT tells you how
long a frame's instructions take.

## A bouncing ball

A thrown ball moves sideways at a steady speed, while its up-and-down
speed changes all the time: gravity takes a little off it every
moment. So the ball needs four numbers: where it is (x and y) and how
fast it's going (vx and vy). Each frame:

1. gravity takes a bit off vy;
2. the ball moves by vx and vy;
3. if it's hit the floor, vy turns round (and loses some speed, since
   real balls don't bounce back as high);
4. if it's hit a wall, vx turns round.

```logo
to ball.step
make "vy :vy - 0.5
make "x :x + :vx
make "y :y + :vy
if :y < -100 [make "y -100 make "vy (- :vy) * 0.8]
if or :x > 150 :x < -150 [make "vx (- :vx)]
setxy :x :y
end

to throw.ball
make "x -150
make "y 100
make "vx 2
make "vy 0
penup setxy :x :y
end
```

With the pen down, the turtle draws the path the ball takes:

```logo
clearscreen hideturtle
throw.ball pendown setpc 7
repeat 300 [ball.step]
```
<!-- picture: bounce-path -->

Each bounce is lower than the last, because of the 0.8. Change it to
1 and the ball bounces for ever; to 0.5 and it soon stops.

### Watching it move

With the pen up, a ball shape, and a wait in each frame, it's an
animation. Here's a ball shape, using `pic` from chapter 43:

```logo norun
putsh 1 pic [
  ................
  ................
  ................
  ................
  ......OOOO......
  .....OOOOOO.....
  ....OOWOOOOO....
  ....OWOOOOOO....
  ....OOOOOOOO....
  ....OOOOOOOO....
  .....OOOOOO.....
  ......OOOO......
  ................
  ................
  ................
  ................
]
clearscreen setsh 1 showturtle
throw.ball
repeat 300 [ball.step wait 1]
```

## Sound at the right moment

A bounce wants a sound. TONE waits for its note to finish, which
would freeze the ball, so use BGTONE, which plays in the background
(chapter 11). The bounce is the moment vy turns round, so that's where
the sound goes, with a pitch that drops as the bounces get smaller:

```logo norun
to ball.step
make "vy :vy - 0.5
make "x :x + :vx
make "y :y + :vy
if :y < -100 [
  make "y -100
  make "vy (- :vy) * 0.8
  bgtone 200 + 40 * :vy 3
]
if or :x > 150 :x < -150 [make "vx (- :vx) bgtone 800 2]
setxy :x :y
end
```

## Steady timing

`repeat 300 [ball.step wait 1]` keeps Logo busy until the ball's
done. `when [every 1] [ball.step]` runs a frame every sixtieth of a
second in the background instead, so the prompt is free and you can
type while it bounces:

```logo norun
throw.ball
when [every 1] [ball.step]
```

`clearwhens` stops it. If a frame takes longer than the time between
frames, frames are simply late: the ball slows down rather than
skipping.

## Several things at once

Every WHEN runs by itself, so a scene can have several things going
on at their own speeds. This one has colour-cycling water from chapter
40, a bouncing ball, and a bird from chapter 43 flapping its way
across the sky:

```logo norun
clearscreen hideturtle
waterfall
throw.ball
tell 1 setsh 1 showturtle
tell 2 setsh 5 showturtle penup setxy -150 90 setheading 90 setspeed 20
when [every 3] [cycle 100 115]
when [every 1] [ask 1 [ball.step]]
when [every 12] [ask 2 [flap]]
```

(Load chapters 40 and 43's procedures first: `waterfall`, `cycle`,
`pic` and `flap`, and the bird shapes.) ASK gives one instruction list
to one turtle without changing which turtles are told, so each WHEN
moves the right one.

## Keeping it fast

- **Move turtles rather than redrawing** where you can.
- **Draw less each frame.** A shape with fewer lines is quicker to draw
  and undraw.
- **Change colours instead of pixels.** Cycling 16 colours is quicker
  than redrawing anything.
- **Measure.** `(timeit [ball.step] 100)` says how long one frame's
  instructions take. A frame for 30 frames a second has 33
  milliseconds.

## Things to try

- Throw several balls at once, each a turtle with its own x, y, vx and
  vy. (Property lists from chapter 20, one per turtle, are a tidy
  place to keep them.)
- Make the ball's walls the edges of the screen, using FENCE, or WHEN
  [edge 1] from chapter 11.
- Add a paddle that follows the mouse along the bottom, and make the
  ball bounce off it: the start of a game, which is what part 7 is
  about.
