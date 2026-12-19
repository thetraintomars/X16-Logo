# 10. Growing patterns: procedures that use themselves

A procedure can use other procedures: `house` used `square` and
`triangle`. It can also use *itself*. That sounds like a trick, but it's
one of the most powerful ideas in programming, and it's called
**recursion**.

## Going on for ever

```logo
to spin
fd 5 rt 10
spin
end
```

```logo norun
cs
spin
```

`spin` takes a step, turns, and then does `spin` again, which takes a
step, turns, and does `spin` again... The turtle goes round a circle
for ever. Press **Ctrl+C** to stop it.

## Growing as it goes

Now give the procedure an input, and make the input a little bigger
each time it uses itself:

```logo
to spiral :size
fd :size rt 90
spiral :size + 2
end
```

```logo norun
cs
spiral 2
```

Each line is 2 steps longer than the one before, so the turtle draws a
square spiral, growing until it runs off the screen and wraps round.
Press Ctrl+C to stop it.

## Knowing when to stop

A procedure that goes on for ever needs Ctrl+C. Better: tell it when to
stop. `stop` ends the procedure it's in, and `if` from chapter 9 decides
when:

```logo
to spiral :size
if :size > 200 [stop]
fd :size rt 90
spiral :size + 2
end
```

```logo
cs
spiral 2
```
<!-- picture: spiral -->

![a square spiral growing out from the middle](img/spiral.png)

The first line is the **stop rule**. Each time `spiral` starts, it
checks the size first, and when it's over 200, it stops instead of
drawing.

Change the turn, and you get a different spiral. This one takes the
angle as a second input:

```logo
to polyspi :size :angle
if :size > 150 [stop]
fd :size rt :angle
polyspi :size + 3 :angle
end
```

```logo
cs
polyspi 3 121
```
<!-- picture: polyspi -->

![a triangular spiral, twisting slightly as it grows](img/polyspi.png)

Try angles near the corners of shapes: 89, 91, 119, 121, 143, 145.

Put spaces round the `+` and `-` signs in sums like `:size + 3`. Logo
reads `:size -3`, with a space only before the minus, as two separate
things: the size, then the number minus three.

## Counting down

Recursion works with words and numbers too, not just pictures:

```logo
to countdown :n
if :n = 0 [print [Lift off!] stop]
print :n
countdown :n - 1
end
```

```logo
countdown 5
```

```text
5
4
3
2
1
Lift off!
```

## Coming back

What happens to instructions *after* the procedure uses itself? They
wait until the inner one finishes, then run, in the opposite order:

```logo
to there.and.back :n
if :n = 0 [stop]
print :n
there.and.back :n - 1
print :n
end
```

```logo
there.and.back 3
```

```text
3
2
1
1
2
3
```

Each `there.and.back` prints its number, starts a smaller one, waits
for it to finish, then prints its number again. This is what lets
recursion draw things that branch.

## Trees

A tree is a trunk with two smaller trees on top. That's a recursive
description, so it's a recursive procedure:

```logo
to tree :size
if :size < 5 [stop]
fd :size
lt 30 tree :size * 0.7
rt 60 tree :size * 0.7
lt 30 bk :size
end
```

```logo
cs
pu bk 100 pd
tree 60
```
<!-- picture: tree -->

![a branching tree, each branch splitting into two smaller ones](img/tree.png)

The trunk is `fd :size`. Then the turtle turns left and draws a smaller
tree, turns right and draws another, and finally walks back down the
trunk. That last line matters: each tree finishes exactly where it
started, facing the same way, so the tree that used it can carry on
from the right place. That's the tidy-up habit from chapter 4, and
recursion depends on it.

Colours make it look more like a real tree: brown for the thick
branches, green for the thin ones:

```logo
to tree :size
if :size < 5 [stop]
ifelse :size > 20 [setpc 9] [setpc 5]
fd :size
lt 30 tree :size * 0.7
rt 60 tree :size * 0.7
lt 30 pu bk :size pd
end
```

The last line now walks back with the pen up. Without that, the
turtle would draw down each branch again in the colour of the last
twig it drew, and the whole tree would turn green.

```logo
cs
pu bk 100 pd
tree 60
setpc 1
```
<!-- picture: colour-tree -->

![the same tree with a brown trunk and green twigs](img/colour-tree.png)

## A snowflake

This line is made of four smaller copies of itself, with a bump in the
middle. Each copy is made of four smaller copies, and so on, down to
the **level** you ask for:

```logo
to koch :size :level
if :level = 0 [fd :size stop]
koch :size / 3 :level - 1
lt 60
koch :size / 3 :level - 1
rt 120
koch :size / 3 :level - 1
lt 60
koch :size / 3 :level - 1
end
```

Level 0 is a straight line. Level 1 has one bump, level 2 has bumps on
the bumps:

```logo
cs
pu setxy -150 60 seth 90 pd
koch 90 0
pu setxy -150 0 pd
koch 90 1
pu setxy -150 -60 pd
koch 90 2
```

Three of them round a triangle make a snowflake:

```logo
to snowflake :size :level
repeat 3 [koch :size :level rt 120]
end
```

```logo
cs
pu setxy -80 45 seth 90 pd
snowflake 160 3
```
<!-- picture: snowflake -->

![a snowflake shape with jagged edges](img/snowflake.png)

It's named after Helge von Koch, a mathematician who described it in
1904.

## Things to try

- Make `spiral` take the turn as an input. What happens with 60? With
  72?
- Write `countup :n`, which prints from 1 up to n. (Hint: use the
  "coming back" idea.)
- Change the tree's angles, or its 0.7. Make a tree with three branches
  at each fork.
- Make the tree a little random: use `:size * (random 6 9) / 10`
  instead of `:size * 0.7`.
- Draw the snowflake at levels 1, 2 and 4. Which level takes the
  longest, and why?
