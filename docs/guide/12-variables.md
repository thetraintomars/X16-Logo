# 12. Boxes with names

Part 1 was about pictures and sound. Part 2 is about information:
numbers, words and lists, and programs that remember things and talk
to you.

The first thing a program needs is somewhere to keep what it knows.

## MAKE

`make` puts something in a named box. Logo calls the box a
**variable**:

```logo
make "score 0
```

That makes a box called `score` and puts 0 in it. The `"` in front of
`score` means "the word score itself", just as in `edit "square`.

To get at what's in the box, put a colon in front of the name:

```logo
print :score
```

```text
0
```

You've seen colons before: inputs to procedures, like `:size`, are
boxes too. Logo fills them when the procedure starts.

## Changing what's in the box

`make` with the same name replaces what's in the box. To add 10 to the
score, work out the new value and put it back:

```logo
make "score :score + 10
print :score
```

```text
10
```

Read it from right to left: take what's in `score`, add 10, and put the
answer in `score`. Do it again and the score is 20.

A box can hold a word or a list as well as a number:

```logo
make "name "Ada
make "pet [a big brown dog]
print :name
print :pet
```

```text
Ada
a big brown dog
```

## Words in sentences

Inside square brackets, Logo doesn't look anything up. It prints
exactly what's there:

```logo
print [Hello :name]
```

```text
Hello :name
```

To put the value in, build the sentence with `sentence` (`se` for
short), which joins words and lists into one list:

```logo
print sentence [Hello] :name
print (sentence [My pet is] :pet [and it likes] :name)
```

```text
Hello Ada
My pet is a big brown dog and it likes Ada
```

The round brackets in the second line let `sentence` take more than
two inputs.

## A turtle that remembers

This turtle keeps count of how far it has walked. `walk` moves it and
adds the distance to a box called `walked`:

```logo
to walk :steps
fd :steps
make "walked :walked + :steps
end
```

```logo
cs
make "walked 0
walk 50 rt 90 walk 30 rt 90 walk 50
print :walked
```

```text
130
```

## A box that doesn't exist yet

If you use a box before putting anything in it, Logo says so:

```logo norun
print :nothing
```

```text
nothing has no value
```

## Boxes inside procedures: LOCAL

The boxes made by `make` are **global**: every procedure can see them,
and they stay after the procedure ends. That's what `walk` needed, but
it can cause surprises: two procedures that both use a box called `x`
will change each other's `x`.

`local` makes a box that belongs to one procedure. It's thrown away
when the procedure ends:

```logo
to fancy.square :size
local "half
make "half :size / 2
repeat 4 [fd :size rt 90]
pu rt 90 fd :half pd
repeat 36 [fd :size * 3.14 / 36 lt 10]
pu bk :half lt 90 pd
end
```

```logo
cs
fancy.square 80
```
<!-- picture: fancy-square -->

![a square with a circle just fitting inside it](img/fancy-square.png)

`half` is half the size: the turtle walks half way along the bottom
to start the circle there, and walks back afterwards. After the
procedure finishes, `half` is gone. Inputs like `:size` work the same
way: they belong to their procedure.

`localmake "half :size / 2` does `local` and `make` in one go.

Which boxes a procedure can see is called its **scope**. A procedure
sees its own inputs and LOCAL boxes, and the global ones. It can also
see the boxes of the procedure that called it: chapter 36 ("A
procedure can see its caller's boxes") shows how.

## Things to try

- Make a variable holding your name and your age, and print a sentence
  using both.
- Write `jump :steps`, which moves the turtle forward with the pen up
  and counts the jumps in a variable `jumps`.
- Make `walk` count turns too: write `turn :angle`, which turns right
  and adds to a variable `turned`. After drawing a square, `turned`
  should be 360.
- What happens if you `make "size 10` and then run `fancy.square 80`?
  Does the square use 10 or 80? Why?
