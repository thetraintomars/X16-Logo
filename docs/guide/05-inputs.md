# 5. Inputs

The `square` procedure always draws squares 60 steps wide. If you want
a small one, you need another procedure, `smallsquare`, and another
for a big one... That's a lot of procedures that are almost the same.

`fd` doesn't have this problem: `fd 10` and `fd 100` are the same
command with different **inputs**. Your procedures can take inputs too.

## A square of any size

```logo
to square :size
repeat 4 [fd :size rt 90]
end
```

`:size` is a name for the input. When you type `square 30`, Logo
starts the procedure with `size` standing for 30, and everywhere the
procedure says `:size`, Logo uses 30. The colon means "the value of":
`:size` is "the value of size".

```logo
cs
square 30
square 60
square 90
```
<!-- picture: nested-squares -->

![three squares of different sizes sharing a corner](img/nested-squares.png)

(If you already have a `square` without an input from chapter 4, Logo
replaces it with this one.)

## Arithmetic with inputs

Inputs can be used in sums. This draws a rectangle twice as wide as it
is tall:

```logo
to rectangle :height
repeat 2 [fd :height rt 90 fd :height * 2 rt 90]
end
```

```logo
cs
rectangle 40
```

## More than one input

A procedure can have several inputs. Remember the rule from chapter 3:
a shape with any number of equal sides turns 360 divided by the number
of sides at each corner. With two inputs, one procedure can draw every
one of those shapes:

```logo
to poly :sides :size
repeat :sides [fd :size rt 360 / :sides]
end
```

```logo
cs
poly 3 80
poly 4 80
poly 5 80
poly 6 80
poly 8 60
poly 30 15
```
<!-- picture: polys -->

![shapes with 3, 4, 5, 6, 8 and 30 sides from one corner](img/polys.png)

The inputs go in the same order as in the `to` line: first the number
of sides, then the size.

## Changing the input each time

`repeat` has a helper, `repcount`, which says which time round it is:
1 the first time, 2 the second, and so on. Using it as an input gives
each shape a different size:

```logo
cs
repeat 20 [square repcount * 6]
```

And with a turn, a spiral of squares:

```logo
cs
repeat 36 [square repcount * 3 rt 10]
```
<!-- picture: square-spiral -->

![a spiral of growing squares](img/square-spiral.png)

## A flower

A petal can be made from two curves, each a quarter of a circle.
`curve` draws one side; `petal` draws two, back to back:

```logo
to curve :size
repeat 9 [fd :size rt 10]
end

to petal :size
repeat 2 [curve :size rt 90]
end

to flower :petals :size
repeat :petals [petal :size rt 360 / :petals]
end
```

```logo
cs
flower 8 6
```
<!-- picture: flower -->

![a flower with eight petals](img/flower.png)

Try `flower 5 8` or `flower 12 4`.

## Things to try

- Write `triangle :size`, and use it to draw triangles inside each
  other.
- Write `star :size` for a five-pointed star.
- Write `circle :size`, a circle whose size you choose. (Hint: use
  `repeat 36` and change the step.)
- What happens with `poly 5 60` if you change `rt 360 / :sides` to
  `rt 720 / :sides`? Which numbers of sides make stars?
- Make `curve` take a second input for how far round it goes, and use
  it to make fatter or thinner petals.
