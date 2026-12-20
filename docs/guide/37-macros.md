# 37. Making your own control words

IF, REPEAT and WHILE are *control words*: they decide which
instructions run, and how often. This chapter shows how to add new
ones to Logo, using macros, and backquote, a handy way to build the
lists that macros give back.

## A first try with a procedure

Logo has IF, but no UNLESS ("do this unless something is true"). Here
it is as an ordinary procedure, taking the test and the instructions
as lists:

```logo
to unless.proc :test :instructions
if not run :test [run :instructions]
end
```

```logo
unless.proc [1 = 2] [print [one and two are different]]
```

```text
one and two are different
```

That looks fine. But try OUTPUT inside it:

```logo
to check :n
unless.proc [:n > 0] [output "small]
output "big
end
```

```logo
show check 5
```

```text
big
```

```logo error
show check -1
```

```text
You don't say what to do with small  in check
[unless.proc [:n > 0] [output "small]]
```

The OUTPUT runs inside `unless.proc`, so it's `unless.proc` that
outputs "small, not `check`. Then `check` has an answer it doesn't
know what to do with. The same goes for STOP and LOCALMAKE: inside a
procedure like this, they act for the wrong procedure.

## Macros

A *macro* is a procedure that outputs instructions instead of running
them. Logo then runs those instructions in place of the macro, as if
they'd been typed there. So OUTPUT, STOP and LOCALMAKE in them act for
the procedure that used the macro.

You write one with `.macro` instead of `to`:

```logo
.macro unless :test :instructions
output (list "if "not :test :instructions)
end
```

```logo
to check2 :n
unless [:n > 0] [output "small]
output "big
end
```

```logo
show check2 5
show check2 -1
```

```text
big
small
```

MACROEXPAND shows what a macro gives back, without running it. It's
the first thing to try when a macro misbehaves:

```logo
show macroexpand [unless [:n > 0] [output "small]]
```

```text
[if not [:n > 0] [output "small]]
```

NOT, like IF, runs a list it's given, so `not [:n > 0]` works out the
test.

### Why the test goes in brackets

A macro's inputs are worked out before the macro sees them, like any
procedure's. Without brackets, `unless :n > 0 [...]` would hand the
macro the word `false`, and it would build `[if not false ...]`.
Running that, Logo looks for a procedure called `false`. With
brackets, the macro gets the test itself, and puts it into the
instructions to be worked out when they run.

## A loop of your own

A loop is a control word that comes back to itself. This WHILE gives
back an IF whose instructions end by using `my.while` again:

```logo
.macro my.while :test :body
output (list "if :test (sentence :body (list "my.while :test :body)))
end
```

```logo
make "i 1
my.while [:i < 4] [print :i make "i :i + 1]
```

```text
1
2
3
```

The list it builds gets hard to read. Backquote fixes that.

## Backquote

A backquote, written `` ` ``, makes a copy of a list with some parts
filled in. Inside it:

- `,:name` puts in the value of a variable;
- `,[instructions]` puts in the result of running them;
- `,@:name` puts in the *items* of a list, without its brackets.

```logo
make "n 3
make "colours [red green]
show `[n is ,:n and one more is ,[:n + 1]]
show `[a ,:colours b]
show `[a ,@:colours b]
```

```text
[n is 3 and one more is 4]
[a [red green] b]
[a red green b]
```

Everything without a comma is copied as it is. So the list you write
looks like the list you get, with gaps filled in.

Here's UNLESS again, written with backquote:

```logo
.macro unless :test :instructions
output `[if not ,:test ,:instructions]
end
```

```logo
unless [2 > 3] [print [two is not more than three]]
```

```text
two is not more than three
```

And chapter 35's `times`, which built a template with LIST, is
clearer too:

```logo
to times :n
output `[? * ,:n]
end
```

```logo
show times 4
show map times 4 [1 2 3]
```

```text
[? * 4]
[4 8 12]
```

Backquote isn't only for macros. Any procedure that builds
instructions or templates can use it.

## A drawing loop

The last macro repeats instructions with a counter you name, a little
like FOR but simpler to type:

```logo
.macro count.with :name :times :body
output `[for [,:name 1 ,:times] ,:body]
end
```

```logo
show macroexpand [count.with "k 3 [print :k]]
```

```text
[for [k 1 3] [print :k]]
```

```logo
clearscreen
count.with "side 40 [forward :side * 4 right 144]
```
<!-- picture: count-with -->

## When to use a macro

Use an ordinary procedure if you can; it's simpler, and easier to
test. Use a macro when the new word has to run instructions as if
they were written in the procedure that uses it: when they might
contain OUTPUT, STOP or LOCALMAKE, or when they make a loop.

## Things to try

- Write `until.done [test] [instructions]`, which runs the
  instructions over and over until the test is true. (Compare
  `my.while`.)
- Write a macro `twice.do [instructions]` that runs instructions two
  times, and check `stop` inside it ends the procedure that used it.
- Use MACROEXPAND on `my.while` with a short test, and work through
  what Logo runs, step by step.
