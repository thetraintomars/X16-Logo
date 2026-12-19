# 11. Many turtles, moving by themselves

So far there's been one turtle, and it only moved when you told it to.
X16 Logo has 32 turtles, and they can walk on their own while your
program does other things. That's how games are made.

## Talking to several turtles

The turtles are numbered from 1 to 32. Turtle 1 is the one you've been
using. `tell` chooses which turtles your commands go to:

```logo
cs
tell 2
fd 50
tell 3
rt 90 fd 50
tell 1
```

A new turtle appeared for each `tell`, starting in the middle, facing
up. Each turtle has its own position, heading and pen colour.

`tell` can take a list of turtles, and then every command goes to all
of them:

```logo
cs
tell [1 2 3 4]
fd 40
```

They all walked the same way, on top of each other, so you only see
one line. To make them different, use `each`. It runs a list of
instructions for each turtle in turn, and inside it `who` is the
number of the turtle whose turn it is:

```logo
cs
tell [1 2 3 4]
each [seth 90 * who setpc who + 1]
repeat 36 [fd 5 rt 10]
```
<!-- picture: four-circles -->

![four circles in four colours, each starting from the middle](img/four-circles.png)

Each turtle faced a different way, so the same `repeat` drew four
circles, in four colours, at once.

`ask` gives instructions to some turtles without changing who you're
talking to:

```logo
ask 2 [fd 30]
print who
```

`who` on its own says which turtles you're talking to: still all four.
Go back to just turtle 1, with a white pen again:

```logo
tell 1
setpc 1
```

## Turtles that move by themselves

`setspeed` starts the told turtles walking, a number of steps every
second, until you tell them otherwise:

```logo
cs
setspeed 30
```

The turtle walks off upwards and keeps going, wrapping round the
screen. While it walks, you can still type. Try turning it:

```logo
rt 45
```

It changes direction without stopping. `setspeed 0` stops it:

```logo
setspeed 0
```

Moving turtles draw a line behind them if their pen is down. `settrail`
can make them leave dots instead, one every few sixtieths of a second,
so the spacing shows how fast they were going:

```logo
cs
settrail [dots 6]
rt 90 setspeed 60
wait 120
lt 90 setspeed 120
wait 60
setspeed 0
settrail "lines
```
<!-- picture: dots -->

![a dotted path, the dots further apart where the turtle went faster](img/dots.png)

`wait 120` waits two seconds, while the turtle walks by itself.

## Turtles that drift

`setspeed` moves a turtle the way it's facing. `setvelocity` moves it
in a fixed direction whichever way it faces, like a spaceship drifting
while it turns. Give it a list: steps per second to the right, and
steps per second up.

```logo
cs
setvelocity [40 20]
repeat 20 [rt 18 wait 6]
setvelocity [0 0]
```

The turtle spun round while it slid up and to the right.

## When something happens: WHEN

`when` tells Logo to watch for something, and what to do each time it
happens. It takes two lists: the thing to watch for, and the
instructions. This counts the seconds:

```logo
make "seconds 0
when [every 60] [make "seconds :seconds + 1]
wait 180
print :seconds
```

`[every 60]` happens every 60 sixtieths of a second. The instructions
run while the program does other things: here, while it waits.

These are some of the things `when` can watch for:

| Watch for | Happens when |
|---|---|
| `[every 30]` | every 30 sixtieths of a second |
| `[touching 1 2]` | turtles 1 and 2 touch |
| `[edge 1]` | turtle 1 hits the edge (after `fence`) |
| `[over 1 4]` | turtle 1 walks over colour 4 |
| `[click]` | the mouse button is clicked |
| `[key]` | a key is pressed |

`whens` lists what Logo is watching for, and `clearwhens` stops
watching for all of them. The STOP key, Ctrl+C, clears them too, and
stops all the turtles that are moving.

```logo
clearwhens
```

## Bouncing off the walls

`fence` puts a fence round the screen: a moving turtle that reaches the
edge stops there instead of wrapping round. Together with `when [edge
1]`, that makes a turtle that bounces:

```logo
cs
fence
seth 70
setspeed 100
when [edge 1] [rt 90 + random 90 setspeed 100 bgtone 880 3]
wait 600
clearwhens
setspeed 0
```
<!-- picture: bounce -->

![a turtle's path bouncing round the edges of the screen](img/bounce.png)

Each time the turtle hits the fence, it turns between 90 and 180
degrees, starts walking again, and beeps. The beep is a `bgtone`, so the
turtle doesn't stop moving while it plays. `wait 600` watches it for ten
seconds.

`wrap` takes the fence away again.

## Cat and mouse

Now put it together. Turtle 1 is a yellow mouse that wanders and
bounces off the walls. Turtle 2 is a red cat that keeps turning to face
the mouse. When they touch, the game is over.

```logo
to mouse
tell 1
setpc 7 pu setxy -100 60 pd
seth 100 setspeed 60
end

to cat
tell 2
setpc 2 pu setxy 100 -60 pd
settrail [dots 6] setspeed 40
end

to caught
print [Caught!]
tell [1 2] setspeed 0
tone 200 30
clearwhens
end

to chase
cs fence
mouse cat
when [edge 1] [ask 1 [rt 90 + random 90 setspeed 60]]
when [every 10] [ask 2 [seth towards 1]]
when [touching 1 2] [caught]
end
```

```logo
chase
wait 900
```
<!-- picture: chase -->

![the mouse's straight path and the cat's dotted curve chasing it](img/chase.png)

`towards 1` is the heading that points at turtle 1, so six times a
second the cat turns to face the mouse.

`chase` only starts things moving and then finishes; the turtles carry
on by themselves, and the `when`s watch them. If they haven't met after
a while, press Ctrl+C to stop them.

## Things to try

- Make eight turtles draw a flower at the same time.
- Give the cat a speed of 70. Who wins now? What if the mouse is
  faster?
- Add a second cat: turtle 3, starting somewhere else.
- Make the mouse change colour every time it bounces.
- Use `when [key]` and `readchar` to steer the mouse with the keys.
  (`readchar` gives the key that was pressed.)
- Make a clock: a turtle whose `when [every 60]` turns it 6 degrees,
  like the second hand.
