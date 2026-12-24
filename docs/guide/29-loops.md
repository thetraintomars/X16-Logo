# 29. Loops in depth

Part 4 is about the ideas that make bigger programs possible. It starts
with something you've used since chapter 3: doing things again. REPEAT
is the simplest loop, and recursion (chapters 10 and 16) is the most
powerful. In between, Logo has a family of loops, each suited to a
different job. This chapter goes through them, with a program for each.

## REPEAT and REPCOUNT

You know `repeat`. Inside it, `repcount` says which time round it is,
starting at 1:

```logo
repeat 5 [type repcount type "| |]
print "
```

```text
1 2 3 4 5
```

Use REPEAT when you know how many times before you start.

## WHILE: as long as something is true

Sometimes you don't know how many times. Here's a famous puzzle: take a
number; if it's even, halve it; if it's odd, multiply by 3 and add 1.
Keep going until you reach 1. Nobody has ever found a number that
doesn't reach 1, but nobody has proved they all do, either. How many
steps does it take?

```logo
to collatz :n
make "steps 0
while [:n > 1] [ifelse 0 = remainder :n 2 [make "n :n / 2] [make "n 3 * :n + 1] make "steps :steps + 1]
output :steps
end
```

```logo
print collatz 6
print collatz 27
```

```text
8
111
```

`while [condition] [instructions]` checks the condition, and if it's
true, runs the instructions, then checks again. The condition is in
square brackets because WHILE has to work it out again each time round.

Something inside the loop must eventually make the condition false, or
it never ends (chapter 23). Here, `:n` changes every time.

## UNTIL: until something is true

`until` is WHILE turned round: it runs the instructions until the
condition becomes true. How many whole numbers, 1 + 2 + 3 + ..., do you
need to add to pass 100?

```logo
make "total 0
make "n 0
until [:total > 100] [make "n :n + 1 make "total :total + :n]
print :n
print :total
```

```text
14
105
```

Use whichever reads more naturally. "While there's food, eat" and
"until you're full, eat" are the same loop.

## DO.WHILE and DO.UNTIL: at least once

WHILE and UNTIL check first, so their instructions might not run at
all. `do.while` and `do.until` run the instructions first and check
afterwards, so they always run at least once. Notice that the order of
the inputs is swapped too:

```logo
make "x 10
while [:x < 5] [print [while: never]]
do.while [print [do.while: once]] [:x < 5]
```

```text
do.while: once
```

That's what you want for "ask a question, and ask again if the answer
was no good": you always have to ask at least once.

## FOR: counting

`for` counts with a variable you name. Its first input is a list: the
name, where to start, where to stop, and (if you like) how big a step:

```logo
for [i 1 10 3] [type :i type "| |]
print "
for [i 10 1 -3] [type :i type "| |]
print "
for [i 1 2 0.5] [type :i type "| |]
print "
```

```text
1 4 7 10
10 7 4 1
1 1.5 2
```

Without a step, FOR counts by 1 (or by -1, if the end is smaller than
the start). FOR is clearer than REPEAT with `repcount` when the numbers
don't start at 1, or go down, or go up in steps.

Each member of the list is one value. A variable works, but a sum
doesn't: in `for [i 0 :n - 1]` the end is just `:n`, and the `- 1` is
ignored, so the loop goes one further than it looks:

```logo
make "n 3
for [i 0 :n - 1] [type :i type "| |]
print "
```

```text
0 1 2 3
```

Put the sum in a list of its own: FOR runs a member that is a list
and uses its value. (Round brackets don't work there.)

```logo
for [i 0 [:n - 1]] [type :i type "| |]
print "
```

```text
0 1 2
```

Or work the number out first, and give FOR the variable:

```logo
make "last :n - 1
for [i 0 :last] [type :i type "| |]
print "
```

```text
0 1 2
```

FOR loops can go inside each other. This prints a multiplication table:

```logo
for [row 1 3] [for [col 1 4] [type :row * :col type "| |] print "]
```

```text
1 2 3 4
2 4 6 8
3 6 9 12
```

## FOREACH: one thing at a time

`foreach` goes through a list (or a word) and runs its instructions
for each member, with `?` standing for the member. `#` says which one
it is, counting from 1:

```logo
foreach [red green blue] [(print # ?)]
foreach "hello [type uppercase ?]
print "
```

```text
1 red
2 green
3 blue
HELLO
```

Use FOREACH whenever you want to do something with every item of a
list. It's shorter and clearer than counting through it with `item`.

FOREACH goes through an array (chapter 20) too. There `#` is the
item's number in the array, the one `setitem` takes, so a FOREACH can
change every item in place:

```logo
make "prices {10 25 40}
foreach :prices [setitem # :prices ? * 2]
show :prices
```

```text
{20 50 80}
```

FOREACH reads the array's items when it starts, so `?` is always the
item as it was then, even after a `setitem` changes it. An array that
counts from 0, like `(array 9 0)`, has a `#` that counts from 0 too.

## Leaving a loop early

Inside a procedure, `output` and `stop` leave the procedure, and so
they leave any loop they're in as well. This procedure goes through a
list until it finds a number over 100:

```logo
to first.big :list
foreach :list [if ? > 100 [output ?]]
output "none
end
```

```logo
print first.big [5 300 40]
print first.big [5 30]
```

```text
300
none
```

As soon as 300 turns up, `output` hands it back, and the rest of the
list is never looked at.

## FOREVER

`forever` repeats its instructions until something stops it: `stop` or
`output` in a procedure, an error, or Ctrl+C. It's the natural loop for
a game, which goes on until the player quits:

```logo norun
to game
forever [if keyp [if "q = readchar [stop]] move.things]
end
```

## Which loop?

| You know... | Use |
|---|---|
| how many times | `repeat` |
| the numbers to count through | `for` |
| the list to go through | `foreach` |
| when to keep going | `while` (or `do.while` to run at least once) |
| when to stop | `until` (or `do.until`) |
| nothing: it goes on until told to stop | `forever` |

And recursion can do all of these, plus the things none of them can,
such as drawing a tree, where each branch is a smaller tree.

## Things to try

1. Which number under 50 takes the most Collatz steps? Use FOR to try
   them all.
2. Use UNTIL to find the first power of 2 bigger than 1000.
3. Write a FOREACH that prints each word of a sentence backwards
   (chapter 16's `reversed`, or the built-in `reverse`).
4. Use DO.UNTIL to keep asking "Are we there yet?" with `readword`,
   until the answer is `yes`.
5. Print a 5 by 5 table where each entry is the bigger of its row and
   column numbers.
