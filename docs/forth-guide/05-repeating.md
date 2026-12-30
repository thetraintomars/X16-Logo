# Repeating

Computers are good at doing something many times without getting bored.
Forth has two kinds of loop: one that counts, for when you know how many
times, and one that goes on until something happens.

## Counting: DO and LOOP

`DO` takes two numbers: where to stop, then where to start. The words
up to `LOOP` run once for each count, and `I` gives the count each time:

```forth
: count-up ( -- )  6 1 do i . loop cr ;
count-up
```

```text
1 2 3 4 5
```

Notice that it stops *before* 6. A `DO` loop from 1 to 6 runs for 1,
2, 3, 4 and 5: the limit is where it stops, not the last count. So
`10 0 DO` runs ten times, for 0 to 9, which is the most common kind.

The limit and the start can come from the stack, like any other
numbers:

```forth
: stars ( n -- )  0 do ." *" loop cr ;
3 stars
10 stars
```

```text
***
**********
```

## A times table

Loops are at their best inside other words:

```forth
: row ( n -- )  11 1 do dup i * . loop drop cr ;
7 row
```

```text
7 14 21 28 35 42 49 56 63 70
```

`ROW` keeps the number on the stack, copying it each time round with
`DUP` to multiply by `I`, and drops it at the end. A loop inside a loop
makes the whole table:

```forth
: table ( -- )  6 1 do i row loop ;
table
```

```text
1 2 3 4 5 6 7 8 9 10
2 4 6 8 10 12 14 16 18 20
3 6 9 12 15 18 21 24 27 30
4 8 12 16 20 24 28 32 36 40
5 10 15 20 25 30 35 40 45 50
```

Inside `ROW`, `I` is `ROW`'s own count: each loop has its own. (Inside
two loops in one word, `J` is the outer loop's count.)

## Steps other than one

`+LOOP` adds the number on the stack to the count instead of 1. It can
count in fives, or backwards:

```forth
: fives ( -- )  30 0 do i . 5 +loop cr ;
: countdown ( -- )  0 10 do i . -1 +loop ." Lift off!" cr ;
fives
countdown
```

```text
0 5 10 15 20 25
10 9 8 7 6 5 4 3 2 1 0 Lift off!
```

Counting down, the loop stops once it has passed the limit, so 0 is
included.

## Adding things up

A loop can keep a running total on the stack: start with 0 under the
loop, and add to it each time.

```forth
: sum-to ( n -- sum )  0 swap 1+ 1 do i + loop ;
10 sum-to .
100 sum-to .
```

```text
55
5050
```

`0 SWAP` puts the total under the limit; `1+` makes the loop include n
itself. Each time round, `I +` adds the count to the total.

Forth's numbers are 16 bits, from -32768 to 32767, so big totals don't
fit. Multiplying up shows where:

```forth
: factorial ( n -- n! )  1 swap 1+ 1 do i * loop ;
7 factorial .
8 factorial .
8 factorial u.
```

```text
5040
-25216
40320
```

8 factorial is 40320, past 32767: `.` shows those bits as a negative
number. `U.` prints a number as *unsigned*, 0 to 65535, which gets it
right; past 65535 even that wraps round. (Chapter 8 shows the double
numbers Forth uses for bigger values.)

If the limit and the start are the same, `DO` doesn't skip the loop:
it goes the whole way round the 16-bit numbers, 65,536 times. `?DO`
checks first, and skips the loop if they are equal:

```forth
: stars? ( n -- )  0 ?do ." *" loop cr ;
0 stars?
2 stars?
```

```text

**
```

## Until something happens: BEGIN and UNTIL

`BEGIN` ... `UNTIL` repeats until `UNTIL` finds a true flag on the
stack. This one halves a number until it gets to 1, printing each
step:

```forth
: halves ( n -- )  begin dup . 2 / dup 1 < until drop cr ;
100 halves
```

```text
100 50 25 12 6 3 1
```

The test is at the end, so the words run at least once.

## Testing first: BEGIN, WHILE and REPEAT

`BEGIN` ... `WHILE` ... `REPEAT` tests in the middle: while the flag is
true it carries on through to `REPEAT`, which goes back to `BEGIN`;
once it's false, it jumps past `REPEAT`. This counts the digits of a
number, dividing by 10 until nothing is left:

```forth
: digits ( n -- count )  0 swap begin dup 0> while 10 / swap 1+ swap repeat drop ;
12345 digits .
7 digits .
```

```text
5
1
```

The count is kept under the number; each time round, the number is
divided by 10 and the count brought up with `SWAP`, increased, and put
back under.

## Leaving early

`LEAVE` ends a `DO` loop at once. This one looks for the first number
whose square is over 500:

```forth
: first-square-over ( n -- )  100 1 do i dup * over > if i . leave then loop drop cr ;
500 first-square-over
```

```text
23
```

`EXIT` leaves the whole word, from anywhere in it (inside a `DO` loop,
say `UNLOOP` first, to tidy up the loop's counts).

## For ever

`BEGIN` ... `AGAIN` never stops by itself:

```forth norun
: forever ( -- )  begin ." Going " again ;
forever
```

When a word runs and runs, press **Ctrl+C** (or Pause/Break): X16 Forth
stops it, says `Stopped`, and is back at the prompt. Every loop checks
for the key each time round, so even one written by mistake can always
be stopped.

## Things to try

1. Print the even numbers from 2 to 20 with `+LOOP`.
2. Write `POWER` ( base exp -- n ): 2 to the 10 is 1024.
3. Use `DIGITS`' idea to write `SUM-DIGITS` ( n -- sum ): 1234 gives 10.
4. Write a word that prints a triangle of stars: 1 star, then 2, up to
   5, using `STARS` from this chapter.
