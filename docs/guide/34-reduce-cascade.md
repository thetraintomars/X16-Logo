# 34. REDUCE and CASCADE

MAP and FILTER give back lists. The two procedures in this chapter
boil things down to one answer. REDUCE combines all the items of a
list into one, and CASCADE keeps changing a value over and over.

## Combining a list: REDUCE

Adding up a list, the recursive way:

```logo
to total :list
if emptyp butfirst :list [output first :list]
output (first :list) + total butfirst :list
end
```

```logo
show total [1 2 3 4]
```

```text
10
```

Swap `+` for `*` and it multiplies them all; swap it for WORD and it
joins them into one word. REDUCE is that pattern. Its template takes
two inputs and combines them:

```logo
show reduce "sum [1 2 3 4]
show reduce [?1 * ?2] iseq 1 6
show reduce "word [snow ball fight]
show reduce "sentence [[a b] [c] [d e]]
```

```text
10
720
snowballfight
[a b c d e]
```

The second line multiplies 1 × 2 × 3 × 4 × 5 × 6, which is 6
factorial.

A list with one item reduces to that item. An empty list has nothing
to reduce, and that's an error:

```logo
show reduce "sum [5]
```

```text
5
```

```logo error
show reduce "sum []
```

```text
reduce doesn't like [] as input
```

If a list might be empty, check with `emptyp` first, or put a starting
value on the front: `reduce "sum fput 0 :list` gives 0 for an empty
list.

### The order things are combined in

REDUCE starts at the end of the list and works back to the front, so
`reduce "sum [1 2 3 4]` works out 1 + (2 + (3 + 4)). For adding and
multiplying the order doesn't matter. For subtracting it does:

```logo
show reduce [?1 - ?2] [10 3 2]
```

```text
9
```

That's 10 − (3 − 2), not (10 − 3) − 2. The same thing makes this
reverse a word: each letter goes on the end of the reversed rest.

```logo
show reduce [word ?2 ?1] "hello
```

```text
olleh
```

You can see the grouping by combining with `list`, which keeps each
step as a list inside the next:

```logo
show reduce [(list ?1 ?2)] [1 2 3 4]
```

```text
[1 [2 [3 4]]]
```

The innermost list is the first step: 3 and 4, at the end, went
together first.

So when does the order matter? For `sum`, `product`, `word`,
`sentence`, and `bigger` below, any grouping gives the same answer.
For `-`, `/` and `power`, and for anything that builds a list or word
in a shape, like `list`, `fput` or the `word ?2 ?1` above, it changes
the answer. To combine from the front instead, use CASCADE, later in
this chapter ("Combining from the front").

If you've used other languages: Logo's REDUCE is Haskell's `foldr1`.
`reduce` in Python and JavaScript works from the front, like
Haskell's `foldl1`, so `reduce(lambda a, b: a - b, [10, 3, 2])` in
Python gives 5, where Logo's gives 9.

### Combining with your own procedure

Any procedure with two inputs will do. Chapter 33's `bigger` finds the
biggest number in a list:

```logo
to bigger :a :b
if :a > :b [output :a]
output :b
end
```

```logo
show reduce "bigger [12 30 18 45 27]
```

```text
45
```

And MAP and REDUCE together answer a lot of questions in one line.
The total number of letters in a sentence:

```logo
show reduce "sum map "count [the quick brown fox]
```

```text
16
```

## Doing something again and again: CASCADE

`twice` in chapter 32 did a job two times. CASCADE does it as many
times as you like. Its inputs are how many times, the template, and
the starting value:

```logo
show cascade 5 [? * 2] 1
show cascade 3 [word ? ?] "a
```

```text
32
aaaaaaaa
```

The first doubles 1 five times: 2, 4, 8, 16, 32.

Inside the template, `#` counts the rounds, which makes it easy to
build a list:

```logo
show cascade 10 [fput # ?] []
```

```text
[10 9 8 7 6 5 4 3 2 1]
```

### Stopping when something happens

Instead of a number of rounds, CASCADE can take a test. It keeps going
until the test is true:

```logo
show cascade [? > 100] [? * 2] 1
show cascade [? < 1] [? / 2] 1000
```

```text
128
0.976563
```

The first doubles until it passes 100. The second halves 1000 until
it's below 1, which takes ten halvings.

### Several values at once

Sometimes one value isn't enough to keep track of. Fibonacci numbers
(1, 1, 2, 3, 5, 8, …) each come from the two before. With round
brackets, CASCADE can carry two values along, each with its own
template and starting value. `?1` and `?2` are the two values:

```logo
show (cascade 10 [?2] 0 [?1 + ?2] 1)
```

```text
55
```

Each round, the first value becomes the old second value, and the
second becomes the sum of both. After 10 rounds the first value is
the 10th Fibonacci number, and that's what CASCADE outputs.

### Combining from the front

REDUCE works from the end of a list (see "The order things are
combined in" above). To work from the front, start CASCADE with the
first item and combine in the next item each round. `#` is the round,
so the item to take is `item # + 1`, and there's one round fewer than
the list has items:

```logo
make "nums [10 3 2]
show cascade (count :nums) - 1 [? - item # + 1 :nums] first :nums
make "nums [1 2 3 4]
show cascade (count :nums) - 1 [(list ? item # + 1 :nums)] first :nums
```

```text
5
[[[1 2] 3] 4]
```

The first is (10 − 3) − 2. The second shows the grouping: 1 and 2, at
the front, went together first, the mirror image of REDUCE's
`[1 [2 [3 4]]]`.

### A picture with CASCADE

CASCADE's value can be a number the turtle uses. This one draws a
spiral where each side is 1.1 times as long as the last, by giving the
new length back each round:

```logo
to grow :len
forward :len right 89
output :len * 1.1
end
```

```logo
clearscreen
ignore cascade 40 [grow ?] 2
```
<!-- picture: cascade-spiral -->

IGNORE throws away the final length, which we don't need.

## Which one?

| You want | Use |
|---|---|
| to combine every item in a list into one answer | REDUCE |
| to change a value a set number of times | CASCADE with a number |
| to change a value until something is true | CASCADE with a test |
| to keep track of two or more changing values | CASCADE with round brackets |

## Things to try

- Use REDUCE and `bigger` to write `longest`, which finds the longest
  word in a list.
- Use CASCADE to find how many times you can halve 1,000,000 before it
  drops below 1. (Hint: CASCADE gives the value, not the count, so
  carry two values: the number and how many halvings so far.)
- Change the spiral's 1.1 to 1.05 and its angle to 121. What happens?
