# 35. Writing your own

MAP, FILTER, REDUCE and CASCADE are ordinary procedures that take a
template as an input. Nothing stops you writing more of them. This
chapter writes a few, and then goes one step further: procedures that
*make* templates.

## Counting the items that pass a test

FILTER keeps the items that pass; COUNT counts them. Together they
make a new tool:

```logo
to count.if :test :list
output count filter :test :list
end
```

```logo
show count.if "numberp [a 1 b 2 3]
show count.if [[w] (count :w) > 4] [the quick brown fox jumps]
```

```text
3
3
```

## Do they all pass?

`all.p` checks every item, and gives up as soon as one fails. It uses
INVOKE to run the test, the same way `twice` did in chapter 32:

```logo
to all.p :test :list
if emptyp :list [output "true]
if not invoke :test first :list [output "false]
output all.p :test butfirst :list
end
```

```logo
show all.p "numberp [1 2 3]
show all.p "numberp [1 a 3]
show all.p [? > 0] [5 2 8]
```

```text
true
false
true
```

Writing `any.p`, which is true if at least one item passes, is one of
the things to try at the end.

## MAP, written by hand

To show there's no magic in MAP, here it is written with INVOKE and
recursion. It's the `double.all` of chapter 33 with the doubling
replaced by "whatever `:f` says":

```logo
to my.map :f :list
if emptyp :list [output []]
output fput invoke :f first :list my.map :f butfirst :list
end
```

```logo
show my.map [? * 10] [1 2 3]
show my.map "uppercase [x y z]
```

```text
[10 20 30]
[X Y Z]
```

## Doing a job until nothing changes

Some sums get closer to the answer every time you repeat them. Here's
one for a square root: start with a guess, and replace it with the
average of the guess and the number divided by the guess. This
procedure keeps going until the answer stops changing:

```logo
to settle :f :x
localmake "next invoke :f :x
if equalp :next :x [output :x]
output settle :f :next
end
```

```logo
show settle [(? + 100 / ?) / 2] 1
show settle [(? + 2 / ?) / 2] 1
```

```text
10
1.41421
```

`settle` doesn't know anything about square roots. Give it a different
template and it settles something else.

## Lots of jobs on one thing

MAP runs one job on many things. This runs many jobs on one thing:

```logo
to apply.all :jobs :x
output map [invoke ? :x] :jobs
end
```

```logo
show apply.all [sqrt [? * ?] [? + 1]] 16
show apply.all [first last count reverse] "hello
```

```text
[4 256 17]
[h o 5 olleh]
```

Inside the template, `?` is each job in turn and `:x` is still the
input to `apply.all`.

## Sorting your way

SORT puts words in alphabetical order and numbers from smallest up.
Give it a template with two inputs, inside round brackets, and it uses
that to decide which comes first instead:

```logo
show sort [banana fig apple]
show (sort [3 1 2] [?1 > ?2])
show (sort [banana fig apple] [(count ?1) < (count ?2)])
```

```text
[apple banana fig]
[3 2 1]
[fig apple banana]
```

The template answers "should `?1` come before `?2`?" The second line
sorts biggest first, and the third sorts by length.

## Procedures that make procedures

A template is just a list, and procedures can build lists. So a
procedure can build a template and output it:

```logo
to times :n
output (list "? "* :n)
end
```

```logo
show times 3
show invoke times 3 7
show map times 10 [1 2 3]
```

```text
[? * 3]
21
[10 20 30]
```

`times 3` makes the template `[? * 3]`, which MAP or INVOKE then use.
Notice `(list ...)` with round brackets, because LIST normally joins
two things and here there are three.

Joining two jobs into one works the same way. `then` makes a template
that does one job and then the other:

```logo
to then :f :g
output (list "invoke :g "invoke :f "?)
end
```

```logo
show then [? * 2] [? + 1]
show invoke then [? * 2] [? + 1] 5
show map then [? * 2] [? + 1] [1 2 3]
```

```text
[invoke [? + 1] invoke [? * 2] ?]
11
[3 5 7]
```

Building templates with LIST gets fiddly as they grow. Chapter 37
shows backquote, a neater way to build lists like these.

## Things to try

- Write `any.p :test :list`, which outputs true if at least one item
  passes. Then write `none.p` using `any.p`.
- Write `my.filter` with INVOKE and recursion, and check it gives the
  same answers as FILTER.
- Write `plus :n`, which makes a template that adds `:n`. What does
  `map plus 5 [1 2 3]` give?
- Use `settle` to find the cube root of 27. (Hint: average the guess
  with 27 divided by the guess squared, but weight it: the new guess is
  `(2 * ? + 27 / (? * ?)) / 3`.)
