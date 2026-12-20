# 17. Choosing what to do

Programs keep making decisions: is the answer right, which key was
pressed, which way should the turtle go. You've met `if` and `ifelse`.
This chapter adds two more ways of choosing, for when there are many
possibilities: `cond` and `case`.

## IF and IFELSE again

`if` runs its list only when the test is true. `ifelse` has two lists,
one for true and one for false. Either can be used as an operation, to
choose between two answers:

```logo
to sign :n
output ifelse :n < 0 [[negative]] [[not negative]]
end
```

```logo
print sign -5
print sign 3
```

```text
negative
not negative
```

When there are more than two possibilities, `ifelse`s inside `ifelse`s
get hard to read. Here's a mark turned into a grade:

```logo
to grade :mark
output ifelse :mark >= 90 ["A] [ifelse :mark >= 75 ["B] [ifelse :mark >= 50 ["C] ["D]]]
end
```

It works, but the brackets pile up. That's what `cond` is for.

## COND: the first test that's true

`cond` takes a list of **clauses**. Each clause is a test in a list,
followed by what to do. `cond` tries the tests in order and uses the
first one that's true. A last clause starting with `else` catches
everything else:

```logo
to grade :mark
output cond [
  [[:mark >= 90] "A]
  [[:mark >= 75] "B]
  [[:mark >= 50] "C]
  [else "D]
]
end
```

```logo
print grade 95
print grade 80
print grade 60
print grade 10
```

```text
A
B
C
D
```

The order matters: a mark of 95 is also at least 75 and at least 50,
but `cond` stops at the first test that's true. The clauses can go on
separate lines inside the big list, which makes them easy to read.

`cond` can run instructions as well as give answers. This turtle
chooses how to move by looking at where it is:

```logo
to keep.inside
cond [
  [[xcor > 140] lt 180 fd 10]
  [[ycor > 100] rt 90 fd 10]
  [else fd 10 rt random 30]
]
end
```

```logo
cs
repeat 300 [keep.inside]
```

## CASE: matching a value

Often the choice depends on what one value *is*: which word was typed,
which day it is. `case` looks a value up in a list of clauses. Each
clause starts with a list of values to match:

```logo
to day.kind :day
output case :day [
  [[saturday sunday] [weekend]]
  [[monday tuesday wednesday thursday friday] [school day]]
  [else [not a day]]
]
end
```

```logo
print day.kind "sunday
print day.kind "wednesday
print day.kind "blursday
```

```text
weekend
school day
not a day
```

A clause can match several values: `saturday` or `sunday` both give
`weekend`. As with `cond`, `else` catches anything that isn't listed.

## A tiny calculator

`case` is good at choosing what to do from a symbol. This calculator
takes a number, a sign and another number:

```logo
to calc :a :op :b
output case :op [
  [[+] :a + :b]
  [[-] :a - :b]
  [[*] :a * :b]
  [[/] :a / :b]
  [else [I can't do that]]
]
end
```

```logo
print calc 6 "* 7
print calc 100 "/ 8
print calc 2 "^ 8
```

```text
42
12.5
I can't do that
```

## A menu

`case` can run instructions too. This menu draws whichever shape you
name:

```logo
to poly :sides :size
repeat :sides [fd :size rt 360 / :sides]
end

to draw.shape :name
case :name [
  [[triangle] poly 3 80]
  [[square box] poly 4 70]
  [[hexagon] poly 6 40]
  [[circle round] repeat 36 [fd 6 rt 10]]
  [else print [I don't know that shape]]
]
end
```

```logo
cs
draw.shape "hexagon
draw.shape "round
draw.shape "blob
```

```text
I don't know that shape
```

In chapter 18, the shape's name will come from the person at the
keyboard.

## Which to use?

| Use | When |
|---|---|
| `if` | do something only when a test is true |
| `ifelse` | choose between two things |
| `cond` | several tests, tried in order |
| `case` | match one value against several possibilities |

## Things to try

- Write `season :month`, which outputs the season for a month's name.
- Add `%` (remainder) to the calculator, using `remainder`.
- Write `describe :n` with `cond`: it outputs `[negative]`, `[zero]`,
  `[small]` (1 to 9) or `[big]`.
- Add more shapes to `draw.shape`, with more than one name each.
- Write `colour.number :name`, which turns `red`, `green` and so on into
  the colour numbers from chapter 6, so `setpc colour.number "blue`
  works.
