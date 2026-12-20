# 32. Procedures as data

So far a procedure's inputs have been numbers, words and lists. A
procedure can also be given *another procedure* as an input, and use it
however it likes. That's the idea behind the next four chapters, and
it's one of the most useful ideas in programming. This chapter shows
the two commands that make it work, APPLY and INVOKE, and the
templates you give them.

## A procedure's name is a word

`"sum` is just a word. APPLY takes a word that names a procedure, and
a list of inputs for it, and runs the procedure on them:

```logo
show apply "sum [3 4]
show apply "word [a b c]
show apply "first [[x y z]]
```

```text
7
abc
x
```

The last one needs double brackets: the list `[[x y z]]` holds one
input for FIRST, and that input is the list `[x y z]`, whose first item
is `x`.

INVOKE is the same, but takes the inputs one by one instead of in a
list. Like SUM, it takes two inputs normally and more inside round
brackets:

```logo
show invoke "first [a b c]
show (invoke "sum 1 2 3)
```

```text
a
6
```

Your own procedures work just as well:

```logo
to square :n
output :n * :n
end
```

```logo
make "job "square
show invoke :job 9
```

```text
81
```

The variable `job` holds a word, and which procedure runs depends on
what's in it. That's the whole trick.

## A procedure that takes a procedure

Here's `twice`, which does any job two times over:

```logo
to twice :f :x
output invoke :f invoke :f :x
end
```

```logo
show twice "square 3
show twice "butfirst [a b c d]
show twice "uppercase "hello
```

```text
81
[c d]
HELLO
```

`twice` doesn't know or care what `:f` does. It works with any
procedure that takes one input and outputs something.

The same idea makes a table of results for any procedure:

```logo
to table :f :list
foreach :list [print (list ? invoke :f ?)]
end
```

```logo
table "sqrt [1 4 9 16]
```

```text
1 1
4 2
9 3
16 4
```

## Templates: procedures without names

Writing `to square` just to pass it to `twice` is a bit of a chore. A
*template* is a little procedure written straight into a list, with no
name. The simplest kind uses `?` for its input:

```logo
show apply [? * ?] [5]
show twice [? + 10] 1
table [word ? ?] [ab cd]
```

```text
25
21
ab abab
cd cdcd
```

When there's more than one input, they're `?1`, `?2` and so on:

```logo
show apply [?1 - ?2] [10 3]
show (invoke [?1 * 10 + ?2] 4 2)
```

```text
7
42
```

INVOKE needs round brackets here, because it's getting three inputs:
the template and two numbers.

Question marks get hard to read in anything longer. The other kind of
template starts with a list of names for its inputs, which then work
like the inputs of a procedure:

```logo
show apply [[x y] :x * 10 + :y] [4 2]
show invoke [[n] :n * :n * :n] 3
```

```text
42
27
```

| Template | Means |
|---|---|
| `[? * 2]` | one input, called `?` |
| `[?1 + ?2]` | inputs called `?1`, `?2`, … |
| `[[w n] item :n :w]` | inputs with your own names |
| `"square` | the procedure called square |

All four can go anywhere a procedure is expected: APPLY, INVOKE,
`twice`, `table`, and the MAP and FILTER of the next chapter.

## Choosing a procedure at run time

Because the procedure is just data, it can come from a list, be picked
at random, or be read from the keyboard:

```logo
foreach [sum difference product quotient] [
  print (list ? apply ? [12 4])
]
```

```text
sum 16
difference 8
product 48
quotient 3
```

This is a small drawing program that shows the idea with the turtle.
Each item in the list is a template for one shape, and the program
draws them all in a row:

```logo
to row.of :shapes
foreach :shapes [invoke ? 30 penup forward 50 pendown]
end

to sq :s
repeat 4 [forward :s right 90]
end
```

```logo
clearscreen penup setxy -130 0 setheading 90 pendown
row.of [sq [repeat 3 [fd ? rt 120]] [repeat 5 [fd ? rt 144]] sq]
```
<!-- picture: shape-row -->

The turtle starts pointing right, so each shape starts from the same line
and the turtle moves along to the next. `sq` is a named procedure; the
triangle and star are templates. `row.of` treats them all the same.

## Why bother?

Without this, you'd write one procedure to square every item in a
list, another to double them, another to make them capitals. They'd
be the same procedure except for one line. Passing that line in as an
input means you write the pattern once. The next chapter shows the
patterns Logo already has built in.

## Things to try

- Write `thrice`, like `twice` but three times. What is
  `thrice [word ? ?] "a`?
- Write `compare :f :g :x`, which prints what two procedures give for
  the same input. Try `compare "sqrt [? / 2] 16`.
- Make a list of drawing templates and use `pick` from chapter 9 to
  draw a random row of shapes.
