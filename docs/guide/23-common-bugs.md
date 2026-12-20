# 23. Mistakes everyone makes

Some mistakes are so common that it's worth learning them by sight.
This chapter collects them in one place: what you see, why it happens,
and how to fix it. Several have come up earlier in the guide; here
they are together.

## Brackets round the instructions

```logo error
repeat 4 fd 50 rt 90
```

```text
fd didn't output to repeat
```

**Why:** `repeat`, `if`, `ifelse` and the other words that run
instructions take them as a *list*, in square brackets. Without the
brackets, Logo tries to work out `fd 50` to get the list.

**Fix:** `repeat 4 [fd 50 rt 90]`.

## A word in quotes, or the value in a box?

```logo error
make :score 0
```

```text
score has no value
```

**Why:** `:score` means "what's in the box called score". `make` needs
the *name* of the box, which is `"score`. Since there's no box yet,
there's no value to look in.

**Fix:** `make "score 0`. The rule: a quote names the box; a colon
opens it.

The opposite mistake doesn't give an error at all, which makes it
harder to spot:

```logo
make "score 10
print "score
print :score
```

```text
score
10
```

## Spaces round minus signs

```logo
to countdown :n
if :n = 0 [stop]
print :n
countdown :n -1
end
```

```logo norun
countdown 3
```

```text
3
3
3
3
...
Stack overflow  in countdown
[if :n = 0 [stop]]
```

**Why:** with a space before the minus but not after it, Logo reads
`-1` as the number minus one. (With no spaces at all, `:n-1`, Logo
works it out as a subtraction, so that's safe; it's the lopsided space
that causes trouble.) So `countdown :n -1` is `countdown 3`
followed by a spare `-1`. `:n` never changes, so the procedure never
reaches its stop rule, and Logo eventually runs out of room to keep
track of all the unfinished `countdown`s.

**Fix:** spaces on both sides: `countdown :n - 1`. Always put spaces
round `+`, `-`, `*`, `/`, `=`, `<` and `>`.

## The test that's the wrong way round

```logo error
if random 2 = 0 [print "heads]
```

```text
random doesn't like false as input
```

**Why:** Logo works out `2 = 0` first, which is `false`, and gives that
to `random`.

**Fix:** put the procedure on the right: `if 0 = random 2 [print
"heads]`, or use round brackets: `if (random 2) = 0 [print "heads]`.
The same trap catches `if count :list = 0` and `if first :w = "a`:
write `if 0 = count :list`, or use brackets.

## No stop rule

```logo
to spiral :size
fd :size rt 90
spiral :size + 5
end
```

**Why:** nothing tells `spiral` when to finish, so it never does.
Here the turtle draws a bigger and bigger spiral, off the screen and
round again, until you press **Ctrl+C**.

**Fix:** a stop rule at the top: `if :size > 200 [stop]`. Every
procedure that uses itself needs one, and the input must get closer to
it each time (see the `-1` mistake above for what happens when it
doesn't).

## Not tidying up

A flower is six petals, turning 60 degrees after each one. This petal
draws one curve, turns, and draws the other, but stops facing a
different way from where it started:

```logo
to petal.untidy
repeat 9 [fd 6 rt 10]
rt 90
repeat 9 [fd 6 rt 10]
end
```

```logo
cs ht
repeat 6 [petal.untidy rt 60]
```
<!-- picture: untidy-flower -->

![A lopsided flower with its petals bunched up on one side](img/untidy-flower.png)

**Why:** `rt 60` assumes each petal leaves the turtle facing the way it
started. This one leaves it turned by 270 degrees, so the petals point
the wrong ways and bunch up on one side.

**Fix:** finish the turn, so the turtle ends where and how it began:

```logo
to petal
repeat 2 [repeat 9 [fd 6 rt 10] rt 90]
end
```

```logo
cs ht
repeat 6 [petal rt 60]
```
<!-- picture: tidy-flower -->

![A flower with six evenly spaced petals](img/tidy-flower.png)

When a drawing comes out lopsided, check each shape on its own: does
it end where it started, facing the same way?

## PRINT where you meant OUTPUT

```logo
to double :n
print :n * 2
end
```

```logo error
print double 5
```

```text
10
double didn't output to print
```

**Why:** `double` prints 10 itself, then gives nothing back, so the
outer `print` has nothing to print.

**Fix:** `output :n * 2`. A procedure that works something out should
*output* it and leave the printing to whoever asked. Then it can also
be used in sums, comparisons and other procedures.

## A box that's gone

```logo
to setup
localmake "lives 3
end
```

```logo error
setup
print :lives
```

```text
lives has no value
```

**Why:** a LOCAL box, and a procedure's inputs, disappear when the
procedure ends.

**Fix:** use `make` without LOCAL for a box the whole program shares,
like `lives` in a game. Use LOCAL for boxes that belong to one
procedure. Or have `setup` *output* the value.

## Numbers that are words

```logo
print 7 = "7
print "3 + 4
```

```text
true
7
```

This one isn't a bug in your program: Logo treats a word made of
digits as a number. It's here because it surprises people who know
other programming languages.

## Things to try

1. Each of these has one of the mistakes from this chapter. Find it
   without typing it in, then check:
   - `repeat 36 rt 10 fd 5`
   - `make "x :x -1`
   - `if count :w = 3 [print "short]`
   - `to half :n print :n / 2 end`, then `fd half 100`
2. Make a lopsided picture of your own by leaving out a turn, then fix
   it.
3. Write `countdown` so that it counts down from any number to 1, then
   prints "Lift off!". Try it with 0. Does it stop?
