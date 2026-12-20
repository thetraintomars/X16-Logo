# 43. Turtle shapes

The turtle doesn't have to look like a turtle. It can be a triangle,
as in many older Logos, or any picture you design, 16 pixels square.
A turtle with your own shape is how a Logo game gets its spaceships,
cars and monsters. This chapter designs shapes, turns them to face the
way the turtle goes, and animates them.

## The shapes Logo has

`setsh` (set shape) changes the told turtles' shape, and `shape` says
which one they have:

```logo
clearscreen
setsh "triangle
show shape
```

```text
triangle
```

`setsh "turtle` brings back the turtle. Both of these turn as the
turtle turns. Here are both, in a few headings:

```logo
to show.off :name
for [i 1 4] [
  tell :i setsh :name showturtle
  penup setxy -120 + 80 * (:i - 1) 0 setheading 45 * (:i - 1)
]
tell 1
end
```

```logo
clearscreen
show.off "turtle
tell [5 6 7 8]
setsh "triangle
for [i 5 8] [tell :i showturtle penup setxy -120 + 80 * (:i - 5) -50 setheading 45 * (:i - 5)]
tell 1
```
<!-- picture: built-in-shapes turtles -->

## Designing a shape

A shape is 16 rows of 16 colours, where 0 means see-through. `putsh`
stores one as shape 1 to 32, and `setsh` with that number uses it.

Writing 256 numbers by hand is hard work, so these two procedures let
you draw each row as a word of letters instead. Each letter stands for
a colour:

```logo
to colour.of :letter
output case :letter [
  [[.] 0] [[W] 1] [[R] 2] [[C] 3] [[P] 4] [[G] 5] [[B] 6] [[Y] 7]
  [[O] 8] [[N] 9] [[K] 11] [[L] 15]
  [else 0]
]
end

to pic :rows
output map [map.se [colour.of ?] ?] :rows
end
```

`pic` turns each word into a list of 16 colours. Here's a red car,
seen from above, pointing up:

```logo
make "car pic [
  ......RRRR......
  .....RRRRRR.....
  ....RRLLLLRR....
  ..KKRRLLLLRRKK..
  ..KKRRRRRRRRKK..
  ....RRRRRRRR....
  ....RRRRRRRR....
  ....RRRRRRRR....
  ....RRRRRRRR....
  ....RRRRRRRR....
  ..KKRRRRRRRRKK..
  ..KKRRLLLLRRKK..
  ....RRLLLLRR....
  ....RRRRRRRR....
  ....YRRRRRRY....
  ................
]
putsh 1 :car
```

```logo
clearscreen
tell iseq 2 8 hideturtle tell 1
setsh 1 showturtle
```
<!-- picture: car turtles -->

(The second line hides the other turtles from the last picture.)

`getsh 1` gives the rows back as lists of numbers.

## Facing the right way

A shape of your own doesn't turn when the turtle turns: the X16 can't
turn a sprite, so the turtle and triangle each have a picture for
every heading. To make your shape turn, store a turned copy for each
direction you need.

Turning the picture a quarter turn to the right means that the new
row 1 is the old column 1, read from the bottom up; the new row 2 is
column 2, and so on:

```logo
to turn.right :rows
output map [[r] reverse map [item :r ?] :rows] iseq 1 16
end
```

```logo
putsh 2 turn.right :car
putsh 3 turn.right turn.right :car
putsh 4 turn.right turn.right turn.right :car
```

Now shapes 1 to 4 face up, right, down and left. `face` picks the one
nearest the turtle's heading:

```logo
to face
setsh 1 + remainder round heading / 90 4
end
```

```logo
clearscreen
tell iseq 5 8 hideturtle
for [i 1 4] [
  tell :i showturtle
  penup setxy -120 + 80 * (:i - 1) 0
  setheading 90 * (:i - 1) face
]
tell 1
```
<!-- picture: four-cars turtles -->

Call `face` after every turn, and the car always points the way it's
going. Eight directions would need eight copies, made by drawing the
diagonal ones yourself.

## Moving pictures

Two shapes swapped back and forth make a simple animation, like a
flip book. Here are two pictures of a bird, wings up and wings down:

```logo
make "wings.up pic [
  ................
  .W............W.
  .WW..........WW.
  ..WW........WW..
  ...WWW....WWW...
  ....WWWWWWWW....
  ......WWWW..Y...
  ......WWWWWYY...
  ........WW......
  ................
  ................
  ................
  ................
  ................
  ................
  ................
]
make "wings.down pic [
  ................
  ................
  ................
  ................
  ................
  ....WWWWWWWW....
  ...WWWWWWW..Y...
  ..WW..WWWWWYY...
  .WW.....WW.WW...
  .W..........WW..
  ..............W.
  ................
  ................
  ................
  ................
  ................
]
putsh 5 :wings.up
putsh 6 :wings.down
```

`flap` swaps them five times a second while the bird flies along by
itself (chapter 11):

```logo norun
to flap
ifelse shape = 5 [setsh 6] [setsh 5]
end

clearscreen setsh 5 showturtle
penup setheading 90 setspeed 30
when [every 12] [flap]
```

`clearwhens` and `setspeed 0` stop it.

## Shapes from Atari Logo

Atari Logo, from 1983, had turtle shapes too: 16 rows of 8 dots, each
row written as one number. Old books and magazines are full of them.
`atari.shape` turns those numbers into a shape for `putsh`, doubling
each dot's width so the shape keeps its proportions. This is the
outline box from the Atari manual:

```logo
putsh 7 atari.shape [255 129 129 129 129 129 129 129 129 129 129 129 129 129 129 255]
```

`(atari.shape numbers colour)` draws it in a colour of your choice
instead of white.

## Things to try

- Design a spaceship, and make shapes 1 to 4 face the four ways. Then
  steer it with the keys (chapter 19), calling `face` after each turn.
- Add more letters to `colour.of`, using the colour table in chapter 6.
- Draw a third bird picture with the wings level, and make `flap` go
  up, level, down, level.
- Make a herd of animated birds: TELL several turtles, give them all
  shape 5, and send them off at different speeds and headings.
