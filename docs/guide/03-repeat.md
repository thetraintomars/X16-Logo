# 3. Doing it again: REPEAT

Drawing a square meant typing `fd 60 rt 90` four times. Computers are
good at doing the same thing again and again, and `repeat` is how you
ask:

```logo
cs
repeat 4 [fd 60 rt 90]
```

`repeat` takes two inputs: how many times, and a list of instructions
in square brackets. It runs the instructions that many times.

## Shapes with equal sides

A triangle has three sides. After drawing all of them, the turtle has
turned all the way round once, 360 degrees, so each corner turns
360 / 3 = 120 degrees:

```logo
cs
repeat 3 [fd 60 rt 120]
```

The same rule works for any shape with equal sides and equal corners:
the turns add up to 360, so each turn is 360 divided by the number of
sides. Logo can do the division for you:

```logo
cs
repeat 5 [fd 60 rt 360 / 5]
repeat 6 [fd 60 rt 360 / 6]
repeat 8 [fd 60 rt 360 / 8]
```
<!-- picture: polygons -->

![a pentagon, a hexagon and an octagon drawn from the same corner](img/polygons.png)

This is called the **Total Turtle Trip Theorem**: when the turtle
walks round a shape and ends facing the way it started, it has turned
360 degrees altogether.

## Circles

With many sides, the shape gets rounder. With 36 sides of 10 steps,
it's a circle as far as your eyes can tell:

```logo
cs
repeat 36 [fd 10 rt 10]
```

And with 360 tiny steps and tiny turns it's even smoother, though it
takes longer to draw:

```logo
cs
repeat 360 [fd 1 rt 1]
```

To draw a bigger circle, take bigger steps. To draw only part of a
circle, an arc, repeat fewer times: `repeat 18 [fd 10 rt 10]` is a
half circle.

## Stars

What happens if the turtle turns more than it needs to? Try 144
degrees, five times:

```logo
cs
repeat 5 [fd 100 rt 144]
```
<!-- picture: star -->

![a five-pointed star](img/star.png)

The turtle went round twice while drawing the star, so the turns add up
to 720 degrees, two full turns: 5 times 144 is 720.

## Repeats inside repeats

The instructions in a `repeat` can include another `repeat`. This draws
a square, turns a little, and does it again, 36 times:

```logo
cs
repeat 36 [repeat 4 [fd 60 rt 90] rt 10]
```
<!-- picture: spinning-squares -->

![36 squares turned round a point, making a flower](img/spinning-squares.png)

Swap the square for any other shape and the turn for any other angle,
and you get a different flower. A few to try:

```logo
cs
repeat 12 [repeat 3 [fd 80 rt 120] rt 30]
```

```logo
cs
repeat 10 [repeat 5 [fd 60 rt 144] rt 36]
```

## Things to try

- Draw a shape with 9 sides. What is each turn?
- Draw a small circle and a big circle.
- Draw a smiley face: a big circle, two small circles for eyes (use
  `pu` and `pd` to move to them), and half a circle for the mouth.
- Try `repeat 7 [fd 100 rt 360 * 3 / 7]`. How many times does the
  turtle go round?
- Make a flower out of circles: repeat a circle, with a turn between
  each one.
