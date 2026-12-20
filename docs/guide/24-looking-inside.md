# 24. Looking inside a program

An error message tells you where a program stopped. The harder
mistakes are the ones where nothing stops: the program runs to the
end and gives the wrong answer. To find those, you need to see what
the program does on the way.

## A wrong answer

This operation should add up a list of numbers:

```logo
to total :nums
if emptyp :nums [output 1]
output (first :nums) + total butfirst :nums
end
```

```logo
print total [10 20 30]
```

```text
61
```

The answer should be 60. There's no error message to help, and the
procedure is only three lines long, so you might spot the mistake by
reading. In a longer program you often won't. Let's find it the way
you'd find it there.

## Printing what's happening

The simplest tool is one you already know: `print`. Add a line that
shows the input each time `total` starts:

```logo
to total :nums
(print [total of] :nums)
if emptyp :nums [output 1]
output (first :nums) + total butfirst :nums
end
```

```logo
print total [10 20 30]
```

```text
total of 10 20 30
total of 20 30
total of 30
total of
61
```

The input gets shorter each time, as it should, and the last one is
empty. So the list is being taken apart properly. The mistake must be
in what comes *back*. Change the extra line to show the answer instead:

```logo
to total :nums
if emptyp :nums [output 1]
localmake "answer (first :nums) + total butfirst :nums
(print [total of] :nums [is] :answer)
output :answer
end
```

```logo
print total [10 20 30]
```

```text
total of 30 is 31
total of 20 30 is 51
total of 10 20 30 is 61
61
```

The total of `[30]` should be 30, and it's 31. The extra 1 comes from
the empty list: `if emptyp :nums [output 1]`. The total of no numbers
at all should be 0.

Printing is quick and works for any program, but you have to change
the procedure to do it, and remember to take the lines out again.

## TRACE

`trace` does that printing for you, without changing the procedure.
Put the mistake back the way it was, and trace `total`:

```logo
to total :nums
if emptyp :nums [output 1]
output (first :nums) + total butfirst :nums
end
```

```logo
trace "total
print total [10 20 30]
```

```text
( total [10 20 30] )
 ( total [20 30] )
  ( total [30] )
   ( total [] )
   total outputs 1
  total outputs 31
 total outputs 51
total outputs 61
61
```

Each time `total` starts, TRACE shows it in round brackets with its
inputs. Each time it finishes, TRACE shows what it output. The
indenting shows which `total` is inside which: the deeper the indent,
the deeper the recursion. You can read the answer straight off the
fourth line: the empty list outputs 1.

Fix the base case and check:

```logo
to total :nums
if emptyp :nums [output 0]
output (first :nums) + total butfirst :nums
end
```

```logo
print total [10 20 30]
untrace "total
```

```text
( total [10 20 30] )
 ( total [20 30] )
  ( total [30] )
   ( total [] )
   total outputs 0
  total outputs 30
 total outputs 50
total outputs 60
60
```

The procedure was redefined but is still traced: TRACE belongs to the
name. `untrace "total` stops it.

## Tracing commands

A command that doesn't output shows `stops` when it finishes:

```logo
to square :size
repeat 4 [fd :size rt 90]
end

to two.squares
square 20
square 40
end
```

```logo
trace "square
two.squares
untrace "square
```

```text
( square 20 )
square stops
( square 40 )
square stops
```

You can trace several procedures at once with a list,
`trace [square two.squares]`, and `traced` tells you what's being
traced.

## Watching a box

TRACE can also watch a variable. Every time something changes it, Logo
tells you what changed it, and where:

```logo
to walk :steps
make "distance :steps * 10
fd :distance
end
```

```logo
trace [[] [distance]]
walk 3
untrace [[] [distance]]
```

```text
Make "distance 30  in walk
[make "distance :steps * 10]
```

The odd-looking list is because TRACE takes up to three lists: the
procedures, the variables, and the property lists to watch. `[[]
[distance]]` means "no procedures, the variable `distance`". This is
useful in a big program where a box has the wrong value and you can't
tell what's changing it.

## When to use which

- **TRACE** is the first thing to try for a procedure that outputs the
  wrong answer, especially a recursive one.
- **Printing** lets you choose exactly what to show, such as working
  values inside a procedure, or a label that says which branch of an
  IF ran.
- **Watching a variable** finds what's changing a box.

## Things to try

1. Trace chapter 16's `reversed` on a short word. How many times does
   it start? What does each one output?
2. This should count the items in a list, but it's wrong. Use TRACE to
   find out why:
   ```
   to how.many :list
   if emptyp :list [output 0]
   output 1 + how.many butfirst butfirst :list
   end
   ```
   Try it on `[a b c d]`, then on `[a b c]`.
3. Trace `square` while drawing a picture from part 1 that uses it.
   How many squares are there?
