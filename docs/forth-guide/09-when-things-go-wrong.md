# When things go wrong

Everyone's programs go wrong, all the time; finding out why is half of
programming. Forth makes some mistakes easy to make (the stack doesn't
check what you put on it), but it also makes them easy to find, because
every word can be tried on its own, at the prompt, with any numbers you
choose.

## What Forth tells you

When something goes wrong, Forth prints a message, empties the stack
and goes back to the prompt. The messages you'll see most:

```forth error
2 3 plsu
```

```text
plsu isn't defined
```

A word Forth doesn't know: usually a typing slip, or a word from a
file that hasn't been included yet.

```forth error
+ .
```

```text
Stack empty
```

A word wanted more numbers than there were.

```forth error
10 0 /
```

```text
Division by zero
```

A mistake inside a definition being compiled throws the half-made word
away, so it can't be used by accident:

```forth error
: broken ( n -- )  dup * nosuchword ;
```

```text
nosuchword isn't defined
```

```forth error
3 broken
```

```text
broken isn't defined
```

## The stack after each step

Most Forth bugs are a word leaving the stack in a different state from
the one its picture says: one number too many, the wrong two swapped.
`.S` shows what is there without changing it, so the first thing to do
with a misbehaving word is run it at the prompt on a small example and
look:

```forth
: area ( w h -- area )  dup * ;
3 4 area .s
```

```text
<2> 3 16
```

The picture says one number should be left, the area, 12. There are
two, and the 16 is 4 × 4: `AREA` squares the height instead of
multiplying the two. The `DUP` shouldn't be there:

```forth
. .
: area ( w h -- area )  * ;
3 4 area .s
```

```text
16 3
<1> 12
```

`DEPTH` ( -- n ) says how many numbers are on the stack. It's useful in
a test:

```forth
drop
: test-area ( -- )  3 4 area  depth 1 =  swap 12 =  and
  if ." area ok" else ." area WRONG" then cr ;
test-area
```

```text
area ok
```

`TEST-AREA` is run with nothing on the stack. It checks that `AREA`
left exactly one number (`DEPTH 1 =`), and that the number is 12; both
must be true.

## Looking inside a word

A word can print its own stack as it goes: put `.S CR` where you want
to look, and take it out again when the word works.

```forth
: sum-squares ( n -- sum )  0 swap 1+ 1 do i dup * .s cr + loop ;
3 sum-squares .
```

```text
<2> 0 1
<2> 1 4
<2> 5 9
14
```

Each line shows the total so far and the next square, just before
they're added.

## Testing a word at a time

Because words are small, the best way to avoid long hunts is to test
each word as you write it, before writing the words that use it. Write
`SQUARE`, try it on 0, 1, 7 and -3; then write `SUM-SQUARES` knowing
`SQUARE` is right. A bug can then only be in the newest word.

Edge cases find the most bugs: 0, 1, negative numbers, the biggest
number allowed, an empty string. A loop that works for 5 may do
something strange for 0 (chapter 5's `?DO`).

## Your own errors: ABORT"

A word can stop the program with a message of its own when it is given
something it can't use. `ABORT"` ( flag -- ) stops with its message if
the flag is true:

```forth
: safe/ ( a b -- a/b )  dup 0= abort" Can't divide by zero" / ;
10 2 safe/ .
```

```text
5
```

```forth error
10 0 safe/ .
```

```text
Can't divide by zero
```

## Catching errors: CATCH and THROW

Sometimes a program should deal with an error itself instead of
stopping. `CATCH` ( xt -- code ) runs a word (given by its *execution
token*: `'` followed by the word's name) and gives 0 if it worked, or
the error's number if it didn't. `THROW` ( code -- ) raises an error
with a number of your own (anything but 0):

```forth
: risky ( n -- )  dup 10 > if 99 throw then . ;
: try ( n -- )  ['] risky catch ?dup if ." caught error " . drop then cr ;
5 try
50 try
```

```text
5
caught error 99
```

`['] RISKY` is `' RISKY` inside a definition. When `RISKY` throws, the
stack is put back as it was before `CATCH`, so the 50 is still there to
be dropped. Forth's own errors have numbers too (the Forth standard's):
division by zero is -10:

```forth
: divide ( a b -- )  ['] / catch if ." can't" drop drop else . then cr ;
7 2 divide
7 0 divide
```

```text
3
can't
```

## When it won't stop

A loop that never ends looks like Forth has stopped responding. Press
**Ctrl+C** (or Pause/Break): the word stops with `Stopped`, and you're
back at the prompt. A word that calls itself for ever (`RECURSE`,
chapter 10) usually stops by itself, with `Return stack full`; one that
calls itself as its very last step is a loop, and Ctrl+C stops that
too.

## Things to try

1. This word should print the numbers from 1 to n, but doesn't:
   `: upto ( n -- ) 1 do i . loop ;`. What does `5 upto` do? Fix it.
2. Write `TEST-SQUARE` that checks `SQUARE` on four numbers and prints
   "ok" or which one failed.
3. Give chapter 7's `SCORE` an `ABORT"` for an index outside 0 to 4.
4. Use `CATCH` to make a `SAFE-DAYS` that prints "no such month" for a
   bad month instead of stopping.
