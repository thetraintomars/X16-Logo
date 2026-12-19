# 9. Chance: random numbers

Everything so far has come out the same every time. Add a little
chance, and the computer can surprise you, and even itself.

## Rolling dice

You met `random` in chapter 1. `random 6` picks one of 0, 1, 2, 3, 4
or 5. A dice shows 1 to 6, so add one:

```logo
print 1 + random 6
print 1 + random 6
print 1 + random 6
```

Or give `random` both ends, in round brackets:

```logo
print (random 1 6)
```

The round brackets tell Logo that this `random` has two inputs instead
of its usual one.

## Picking from a list

`pick` chooses one item from a list:

```logo
print pick [rock paper scissors]
print pick [red green blue yellow]
```

## A random walk

What if the turtle doesn't know where it's going? At each step it turns
a random amount, then walks a little:

```logo
cs
repeat 500 [rt random 360 fd 4]
```

Its path wanders round and round the middle, like a beetle. Here's a
tidier walk: it only ever turns a whole number of right angles, so it
walks on a grid, like a city street map:

```logo
cs
repeat 400 [rt 90 * random 4 fd 8]
```
<!-- picture: city-walk -->

![a wandering path of short horizontal and vertical lines](img/city-walk.png)

`90 * random 4` is 0, 90, 180 or 270: straight on, right, back, or
left.

## Stars in the sky

Random places make a starry sky. `jump` from chapter 8 goes to a point
without drawing, and `star` draws a small star:

```logo
to jump :x :y
pu
setxy :x :y
pd
end

to star :size
repeat 5 [fd :size rt 144]
end
```

```logo
to sky :stars
cs ht
setbg 6
repeat :stars [jump (random -150 150) (random -110 110) setpc pick [1 7 15] star 2 + random 8]
end
```

```logo
sky 60
```
<!-- picture: sky -->

![a blue sky with white and yellow stars of different sizes](img/sky.png)

```logo
setbg 0
```

Each star gets a random place, a colour picked from white, yellow and
light grey, and a random size from 2 to 9.

## Making decisions: IF

Chance is most fun when the program decides something. `if` runs a
list of instructions only when something is true:

```logo
if 0 = random 2 [print [Heads!]]
```

Half the time it prints `Heads!` and half the time nothing. `ifelse`
has two lists: one for true, one for false:

```logo
ifelse 0 = random 2 [print [Heads!]] [print [Tails!]]
```

Notice that the test is written `0 = random 2`, with the 0 first. If
you write it the other way, `random 2 = 0`, Logo reads it as `random (2
= 0)`: it works out `2 = 0` first, which is `false`, then tries to give
`false` to `random`, and complains. Putting the number first, or adding
round brackets, `(random 2) = 0`, makes it clear.

Here's a walk that decides which way to turn by tossing a coin at
every step:

```logo
to coin.walk :steps
repeat :steps [ifelse 0 = random 2 [rt 45] [lt 45] fd 6]
end
```

```logo
cs
coin.walk 300
```

## Random music

Random notes usually sound like a cat walking on a piano. But if you
pick only from notes that sound good together, chance can make music.
These five notes, C D E G A, are a **pentatonic scale**: any of them
sound fine one after another.

```logo
to tinkle :notes
repeat :notes [tone pick [262 294 330 392 440 523] pick [10 10 20]]
end
```

```logo
tinkle 16
```

And with an instrument:

```logo
instrument 11
repeat 16 [play pick [c d e g a >c<]]
```

`>c<` plays the C an octave up, then goes back down for the next note.

## The same surprise again

Sometimes you want a random picture you can draw again, exactly the
same. `rerandom` restarts the random numbers from a **seed**: the same
seed gives the same numbers every time.

```logo
(rerandom 42)
print random 100
(rerandom 42)
print random 100
```

Both print the same number. Put `(rerandom 42)` at the start of a
picture, and it will come out the same each time you draw it. Change
42 to get a different one.

## Things to try

- Write `dice`, which prints two dice and their total.
- Make the stars twinkle: after drawing the sky, keep redrawing random
  stars in black and in white.
- Draw confetti: lots of tiny squares in random colours at random
  places.
- Make a random walk that turns either 60 or -60 degrees each step.
  What shapes appear?
- Write a fortune teller: `print pick [[Yes!] [No.] [Ask again later.]]`
- Make `tinkle` play on a random instrument each time.
