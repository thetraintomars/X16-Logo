# 30. More ways to choose

Chapter 17 introduced IF, COND and CASE. This chapter goes further:
clauses that run several instructions, leaving a procedure from inside
a choice, tests that are only worked out when they're needed, and
programs that build instructions and run them. It ends with TAG and
GOTO, and why you'll rarely want them.

## Clauses that do several things

A clause in `case` or `cond` can hold several instructions, and they
all run. A clause can also end the procedure with `stop` or `output`,
exactly as if the instruction were written straight in the procedure:

```logo
to describe :animal
case :animal [
  [[cat dog hamster] print [a pet] print [it lives in a house]]
  [[lion tiger] print [a big cat] stop]
  [else print [I don't know that one]]
]
print [Thank you!]
end
```

```logo
describe "dog
describe "tiger
describe "emu
```

```text
a pet
it lives in a house
Thank you!
a big cat
I don't know that one
Thank you!
```

The `stop` in the tiger's clause ends `describe` itself, so "Thank
you!" isn't printed for a tiger. That's what makes CASE and COND more
than a tidier IF: they're part of the procedure they're written in.

## Splitting a decision in two

Rock, paper, scissors: who wins? Written as one big COND, the rule is
hard to read:

```logo
to rps.winner :a :b
output cond [
  [[:a = :b] "draw]
  [[(or (and :a = "rock :b = "scissors) (and :a = "paper :b = "rock) (and :a = "scissors :b = "paper))] "first]
  [else "second]
]
end
```

```logo
print rps.winner "rock "scissors
print rps.winner "rock "paper
```

```text
first
second
```

(Notice the round brackets round `or`: with three inputs it needs them,
just like `sum`. Leave them out, and Logo complains "You don't say what
to do with false".)

It's clearer to split it: one procedure knows what each choice beats,
and another uses that to decide the winner:

```logo
to beats :a
output case :a [[[rock] "scissors] [[paper] "rock] [[scissors] "paper]]
end

to winner :a :b
if :a = :b [output "draw]
if :b = beats :a [output "first]
output "second
end
```

```logo
print winner "rock "scissors
print winner "rock "paper
print winner "paper "paper
```

```text
first
second
draw
```

Each procedure does one thing, and each can be checked on its own
(chapter 22). If the rules change (rock, paper, scissors, lizard,
Spock?), only `beats` needs to know.

## Tests that wait: AND and OR with lists

`and` and `or` usually work out all their inputs first. Sometimes that's
a problem:

```logo error
make "x 0
print and :x > 0 1 / :x > 2
```

```text
/ doesn't like 0 as input
```

`:x > 0` is false, so the answer is clearly false, but Logo worked out
`1 / :x` anyway. Put each test in a list instead, and `and` works them
out one at a time, stopping as soon as one is false (`or` stops as soon
as one is true):

```logo
make "x 0
print and [:x > 0] [1 / :x > 2]
```

```text
false
```

This is useful for "check that it's safe, then check the real thing":

```logo
to safe.ratio :a :b
if and [:b <> 0] [:a / :b > 1] [output "bigger]
output "not.bigger
end
```

```logo
print safe.ratio 5 0
print safe.ratio 5 2
```

```text
not.bigger
bigger
```

## Instructions made while the program runs

`run` (chapter 14) runs a list of instructions. Because a list can be
built by the program, a program can decide what to do while it runs:

```logo
make "op "sum
print run (list :op 3 4)
make "op "product
print run (list :op 3 4)
```

```text
7
12
```

`runresult` runs a list and tells you whether it gave an answer. It
outputs a list: empty if nothing was output, or a list of one thing,
the answer:

```logo
show runresult [first [a b]]
show runresult [ignore 1]
```

```text
[a]
[]
```

That lets a program run instructions it didn't write, such as ones
typed by the user, and deal with either kind:

```logo
to try :instr
localmake "r runresult :instr
ifelse emptyp :r [print [(no answer)]] [(print [answer:] first :r)]
end
```

```logo
try [sum 3 4]
try [print "hi]
```

```text
answer: 7
hi
(no answer)
```

## TAG and GOTO

Many old programming languages had a GOTO: "jump to this place in the
program". Logo has one too. `tag "name` marks a place in a procedure,
and `goto "name` carries on from there:

```logo
to countdown :n
tag "again
print :n
make "n :n - 1
if :n > 0 [goto "again]
print [Lift off!]
end
```

```logo
countdown 3
```

```text
3
2
1
Lift off!
```

It works, but compare it with the loops of chapter 29:

```logo norun
to countdown :n
for [i :n 1] [print :i]
print [Lift off!]
end
```

With a loop, you can see at a glance what repeats and when it stops.
With GOTO, you have to follow the jumps to find out, and in a long
procedure with several tags that gets hard very quickly. That's why
most programmers avoid it.

GOTO is in X16 Logo because UCBLogo has it, and because it makes it
easy to type in an old program written for a language like BASIC. For
your own programs, use a loop or recursion.

## Things to try

1. Add lizard and Spock to `beats`. (Each one beats two others, so
   `beats` will need to output a list, and `winner` will use
   `memberp`.)
2. Write `fizzbuzz :n`: it outputs `fizz` if `:n` divides by 3, `buzz`
   if by 5, `fizzbuzz` if by both, and the number itself otherwise.
   Print it for 1 to 20. (Which test must come first?)
3. Write a procedure that asks for an instruction with `readlist`,
   runs it with `runresult`, and prints the answer if there is one.
   You've written your own Logo prompt!
4. Rewrite a procedure with GOTO from an old book or magazine program
   using WHILE or FOR instead.
