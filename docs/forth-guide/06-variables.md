# Variables and constants

The stack is for numbers on their way through a calculation. Some
numbers need to stay around longer: a game's score, how many times
something has happened, a setting the whole program uses. Forth keeps
those in *variables* and *constants*.

## VARIABLE, @ and !

`VARIABLE` makes a new word that names a place in memory for one
number:

```forth
variable score
```

Running `SCORE` doesn't give the number; it gives the *address* of the
place where the number is kept. Two words use the address: `!` ("store")
( n addr -- ) puts a number there, and `@` ("fetch") ( addr -- n ) gets
it back:

```forth
100 score !
score @ .
```

```text
100
```

Read `100 score !` as "100 into score", and `score @` as "score's
value". `?` ( addr -- ) prints a variable's value, a short way of
saying `@ .`:

```forth
score ?
```

```text
100
```

## Changing a variable

To add to a variable, fetch it, add, and store it back, or use `+!` (
n addr -- ), which does all three:

```forth
score @ 50 + score !
score ?
25 score +!
score ?
-75 score +!
score ?
```

```text
150
175
100
```

Words that use a variable read like what they do:

```forth
variable lives
: new-game ( -- )  0 score !  3 lives ! ;
: hit ( -- )  10 score +! ;
: oops ( -- )  -1 lives +! ;
: status ( -- )  ." Score " score ?  ." Lives " lives ? cr ;
new-game hit hit oops hit status
```

```text
Score 30 Lives 2
```

## A counter

Counting how many times something happens is a typical job for a
variable:

```forth
variable rolls
: count-evens ( n -- )  0 rolls !  0 do i 2 mod 0= if 1 rolls +! then loop ;
20 count-evens rolls ?
```

```text
10
```

## CONSTANT

A *constant* is a number with a name that never changes. Running it
gives the number itself, not an address:

```forth
60 constant seconds/minute
24 constant hours/day
seconds/minute 60 * hours/day * .
```

```text
20864
```

That answer is wrong: the seconds in a day, 86,400, don't fit in 16
bits (chapter 5), and what is left once the top bits are lost is 20,864.
Forth doesn't warn you; it's up to the program to keep numbers in range.
Chapter 8 has the double numbers that can hold it. The minutes in a day
fit:

```forth
seconds/minute hours/day * .
```

```text
1440
```

Constants make a program easier to change: if every word uses
`MAX-LIVES` instead of `3`, changing the game means changing one line.

```forth
3 constant max-lives
: new-game ( -- )  0 score !  max-lives lives ! ;
new-game status
```

```text
Score 0 Lives 3
```

## VALUE and TO

A `VALUE` is between the two: it gives its number when run, like a
constant, but `TO` can change it:

```forth
5 value speed
speed .
8 to speed
speed .
```

```text
5
8
```

Use a value for a setting that changes now and then, and is read far
more often than it is changed.

## Stack or variable?

Beginners often use variables for everything, as other languages do.
In Forth it's better to keep the numbers a word is working on on the
stack, and keep variables for what must last between words: the score,
the settings, the state of a game. A word that only uses the stack can
be tested on its own, with any numbers you like, and two of them can
never get in each other's way.

Every variable, constant and value is *global*: there is one of it,
in the dictionary, and every word defined after it can use it. X16
Forth has no local variables, the kind that belong to one call of a
word and go when it ends. The stack takes their place: each call of a
word has its own numbers there, which is why a word that calls itself
(chapter 10) keeps its numbers on the stack, not in a variable. Which
`SCORE` a word uses is settled when the word is compiled: the newest
one defined by then (chapter 3, "Changing your mind").

## Things to try

1. Make a variable `TOTAL`, and a word `ADD` ( n -- ) that adds n to
   it. Add up 5, 10 and 20.
2. Make `HIGH` hold the highest number given to `NOTE-SCORE` ( n -- )
   so far (hint: `MAX`).
3. With constants for the width and height of a room, write `AREA` ( --
   n ).
4. Change `SPEED` with `TO` inside a word: `: faster 1 speed + to speed ;`.
