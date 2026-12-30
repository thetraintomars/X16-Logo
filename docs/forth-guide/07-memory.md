# Memory and arrays

A variable holds one number. A game with ten players needs ten scores;
a drawing program needs a list of points. In Forth these are just
memory: you ask for a block of it, give it a name, and work out where
each number is.

## Memory and addresses

The computer's memory is a long row of *bytes*, each holding a number
from 0 to 255, each with an *address*: its place in the row. A Forth
number (a *cell*) is 16 bits, so it takes two bytes. A variable is two
bytes somewhere in memory, and its name gives the address of the first.

Forth keeps the memory for your words and data in one place, its *data
space*. `HERE` gives the address of the next free byte, and `ALLOT` (
n -- ) takes n bytes, moving `HERE` on:

```forth
here 10 allot here swap - .
```

```text
10
```

`UNUSED` says how many bytes of data space are left; X16 Forth has
24 KB of it.

## Arrays with CREATE

`CREATE` makes a word that gives the address of `HERE`, without taking
any memory. Followed by `ALLOT`, it names a block of memory: an array.
`CELLS` ( n -- bytes ) says how many bytes n cells take (2 each):

```forth
create scores 5 cells allot
```

That's room for five numbers. The first is at `SCORES`, the second one
cell further on, and so on. A word to find a number's place makes the
rest easy:

```forth
: score ( i -- addr )  cells scores + ;
40 0 score !
75 1 score !
62 2 score !
1 score ?
```

```text
75
```

Counting starts at 0: the five scores are 0 to 4. That's because the
first one is 0 cells from the start.

A loop goes through them all:

```forth
90 3 score !  55 4 score !
: .scores ( -- )  5 0 do i score ? loop cr ;
.scores
```

```text
40 75 62 90 55
```

And a loop can work them out too, here the total and the highest:

```forth
: total ( -- n )  0  5 0 do i score @ + loop ;
: best ( -- n )  0  5 0 do i score @ max loop ;
total .
best .
```

```text
322
90
```

## Filling memory at the start

`,` (a comma) ( n -- ) puts a number into the next cell of data space,
moving `HERE` on. After `CREATE`, commas build an array that starts
full: a *table*.

```forth
create days-in 31 , 28 , 31 , 30 , 31 , 30 , 31 , 31 , 30 , 31 , 30 , 31 ,
: days ( month -- n )  1- cells days-in + @ ;
2 days .
9 days .
```

```text
28
30
```

Months count from 1 here, so `DAYS` takes one off before working out
the place.

## Bytes

For numbers from 0 to 255 a whole cell is wasteful. `C@` and `C!` fetch
and store one byte, `C,` puts one byte into data space, and an array of
bytes needs no `CELLS`:

```forth
create counts 10 allot
counts 10 erase
: tally ( digit -- )  counts + dup c@ 1+ swap c! ;
3 tally 7 tally 3 tally 3 tally 0 tally
counts 3 + c@ .
counts 7 + c@ .
```

```text
3
1
```

`ERASE` ( addr n -- ) sets n bytes to 0, so the counts start at
nothing: memory from `ALLOT` holds whatever was there before.
`TALLY` adds one to a digit's count. This is a *histogram*: how many of
each. Printing it with stars:

```forth
: stars ( n -- )  0 ?do ." *" loop ;
: chart ( -- )  10 0 do i . i counts + c@ stars cr loop ;
chart
```

```text
0 *
1
2
3 ***
4
5
6
7 *
8
9
```

## FILL and MOVE

`FILL` ( addr n byte -- ) sets n bytes to one value, as `ERASE` does
with 0. `MOVE` ( from to n -- ) copies n bytes from one place to
another:

```forth
create a 4 cells allot  create b 4 cells allot
10 a !  20 a cell+ !  30 a 2 cells + !  40 a 3 cells + !
a b 4 cells move
b 2 cells + ?
```

```text
30
```

`CELL+` ( addr -- addr+2 ) is the next cell's address, the same as `1
cells +`.

## Where data space is

On the X16, data space is the 24 KB from address $A000 up (Forth keeps
it in banked memory, out of the way of the system). Addresses from
there up are bigger than 32767, so `.` shows them as negative numbers;
`U.` shows them properly, and `HEX` (chapter 8) in the X16's own way,
something like:

```forth
hex scores u. decimal
```

```text
A04C
```

You'll rarely need the number itself: `SCORES` and `CELLS` do the work.
Chapter 11 has the X16's other kinds of memory: a fast area, and the
megabytes of far memory on a big X16.

## Things to try

1. Make an array of 10 cells and fill it with the squares of 0 to 9.
   Print it.
2. Write `AVERAGE` ( -- n ) for the scores array.
3. Make a table of the number of letters in the days of the week, and
   a word that gives one.
4. Use `TALLY` on the digits of a number, one at a time with `10 MOD`
   and `10 /` (like `DIGITS` in chapter 5).
