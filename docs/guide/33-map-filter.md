# 33. MAP, FILTER and FIND

Chapter 16 wrote procedures that walk down a list one item at a time,
using themselves on the rest. Many of those procedures follow the same
few patterns. Logo has those patterns built in, as procedures that take
a template: MAP, FILTER and FIND. This chapter puts each beside the
recursive version it replaces, so you can see they do the same thing.

## Doing something to every item

Here's a recursive procedure that doubles every number in a list:

```logo
to double.all :list
if emptyp :list [output []]
output fput 2 * first :list double.all butfirst :list
end
```

```logo
show double.all [1 2 3]
```

```text
[2 4 6]
```

Change `2 * first :list` to `uppercase first :list` and it makes
every word capitals instead. Change it to `word first :list "s` and it
makes plurals. Everything else stays the same. MAP is that pattern,
with the changing part given as a template:

```logo
show map [? * 2] [1 2 3]
show map "uppercase [a b c]
show map [word ? "s] [cat dog bird]
```

```text
[2 4 6]
[A B C]
[cats dogs birds]
```

MAP always gives back a list the same length as the one it was given,
one answer for each item. It works on the letters of a word too, and
then gives back a word:

```logo
show map [? * 2] "123
show map [[w] count :w] [the quick brown fox]
```

```text
246
[3 5 5 3]
```

### Several lists at once

With round brackets, MAP can walk down two lists side by side. `?1` is
the item from the first list and `?2` from the second:

```logo
show (map [?1 + ?2] [1 2 3] [10 20 30])
show (map [list ?1 ?2] [Ada Bob Cy] [9 7 8])
```

```text
[11 22 33]
[[Ada 9] [Bob 7] [Cy 8]]
```

The second one pairs up names with scores, which is handy for keeping
them together, as chapter 36 will show.

### Knowing where you are

Inside a template, `#` is the position of the current item, starting
at 1:

```logo
show map [list # ?] [gold silver bronze]
```

```text
[[1 gold] [2 silver] [3 bronze]]
```

## Keeping some items

The second pattern keeps only the items that pass a test. Here it is
written out, keeping the even numbers:

```logo
to evens :list
if emptyp :list [output []]
if 0 = remainder first :list 2 [output fput first :list evens butfirst :list]
output evens butfirst :list
end
```

```logo
show evens [1 2 3 4 5 6]
```

```text
[2 4 6]
```

FILTER takes the test as a template. The template has to output TRUE
or FALSE:

```logo
show filter [0 = remainder ? 2] [1 2 3 4 5 6]
show filter "numberp [1 a 2 b 3]
show filter [[w] (count :w) > 3] [the quick brown fox]
```

```text
[2 4 6]
[1 2 3]
[quick brown]
```

A test you use often is worth naming. On a word, FILTER keeps letters:

```logo
to vowelp :letter
output memberp :letter "aeiou
end
```

```logo
show filter "vowelp "elephant
show count filter "vowelp "mississippi
```

```text
eea
4
```

## Finding one item

FIND is FILTER that stops at the first item that passes, and outputs
that item rather than a list. If nothing passes, it outputs the empty
list:

```logo
show find "numberp [a b 3 c 4]
show find [? > 10] [1 2 3]
show find [[w] (last :w) = "y] [cat happy dog sunny]
```

```text
3
[]
happy
```

Chapter 31's unit converter used FIND to look up a rule.

## Lists of numbers to work on

ISEQ makes a list of numbers counting up, which gives MAP and FILTER
something to work on:

```logo
show iseq 1 10
show map [? * ?] iseq 1 10
show filter [0 = remainder ? 3] iseq 1 20
```

```text
[1 2 3 4 5 6 7 8 9 10]
[1 4 9 16 25 36 49 64 81 100]
[3 6 9 12 15 18]
```

## When each answer is a list: MAP.SE

Sometimes each item turns into several. MAP would give a list of lists;
MAP.SE joins them up with SENTENCE instead:

```logo
show map [list ? ?] [a b c]
show map.se [list ? ?] [a b c]
```

```text
[[a a] [b b] [c c]]
[a a b b c c]
```

## A bar chart

MAP and FILTER do the sums; FOREACH does the drawing. This chart takes
a list of numbers, scales them so the tallest bar is 150 steps, and
draws a bar for each:

```logo
to bigger :a :b
if :a > :b [output :a]
output :b
end

to bar :height
repeat 2 [forward :height right 90 forward 20 right 90]
right 90 forward 25 left 90
end

to chart :values
localmake "biggest reduce "bigger :values
foreach map [? * 150 / :biggest] :values [bar ?]
end
```

```logo
clearscreen penup setxy -140 -100 pendown
chart [12 30 18 45 27 9 36]
```
<!-- picture: bar-chart -->

`reduce "bigger :values` finds the biggest number by comparing them two
at a time; REDUCE is the subject of the next chapter.

## Which one?

| You want | Use | Gives back |
|---|---|---|
| a new value for every item | MAP | a list as long as the input |
| only the items that pass a test | FILTER | a shorter list (or the same) |
| the first item that passes | FIND | one item, or `[]` |
| several new values for every item | MAP.SE | one flat list |
| to *do* something for every item | FOREACH | nothing |

The difference between MAP and FOREACH matters: MAP collects answers,
FOREACH runs commands and collects nothing. Drawing a bar is a
command, so it's FOREACH.

## Things to try

- Use MAP to turn `[1 2 3 4 5]` into `[1 4 27 256 3125]` (each number
  to the power of itself).
- Use FILTER to find the numbers from 1 to 100 that end in 7.
- Write `my.map` and `my.filter` yourself, using INVOKE from chapter 32
  and recursion. Check they give the same answers as the real ones.
- Make the bar chart colour each bar with `setpc #`, so the bars come
  out in different colours.
