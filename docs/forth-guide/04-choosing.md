# Choosing

A program that always does the same thing isn't much use. This chapter
is about making Forth decide: is this number bigger than that one, is
it even, is it in range, and doing one thing or another depending on
the answer.

## Comparing

`<` ( a b -- flag ) compares the top two numbers and leaves a *flag*:
true if a is less than b, false if not. In Forth, false is 0 and true
is -1:

```forth
3 5 < .
5 3 < .
```

```text
-1
0
```

Why -1? In the computer a number is 16 bits, and -1 is all 16 of them
set, so a true flag is "every bit on" and false is "every bit off". It
also means any number that isn't 0 counts as true when Forth tests it.
`TRUE` and `FALSE` are words for the two flags.

The comparisons are `<` `>` `=` and `<>` (not equal), and for comparing
with zero, `0=` `0<` `0>` and `0<>`:

```forth
4 4 = .
4 5 <> .
-3 0< .
0 0= .
```

```text
-1
-1
-1
-1
```

## IF and THEN

`IF` takes a flag. If it is true, the words up to `THEN` run; if it is
false, they are skipped. `IF` only works inside a definition (it
decides where to jump in the compiled word), so try it in one:

```forth
: check-age ( age -- )  18 < if ." Too young" cr then ;
12 check-age
30 check-age
```

```text
Too young
```

The second call printed nothing: 30 isn't less than 18, so the words
between `IF` and `THEN` were skipped. At the prompt, `IF` is a mistake:

```forth error
5 0> if ." yes" then
```

```text
if only works inside a definition
```

If `THEN` seems a strange word for the end, read it as "and then carry
on".

## ELSE

`ELSE` gives the other way:

```forth
: even? ( n -- flag )  2 mod 0= ;
: describe ( n -- )  dup .  even? if ." is even" else ." is odd" then cr ;
4 describe
7 describe
```

```text
4 is even
7 is odd
```

A word ending in `?` that leaves a flag, like `EVEN?`, is a Forth habit
worth copying: you can read `n even? if` almost as English.

`DESCRIBE` starts with `DUP .`: the number is printed, and a copy kept
for `EVEN?` to use up.

## One choice inside another

`IF`s can be nested, each with its own `THEN`. This one gives a grade
for a mark out of 100:

```forth
: grade ( mark -- )
  dup 80 > if drop ." A" else
  dup 60 > if drop ." B" else
  40 > if ." C" else
  ." D" then then then cr ;
95 grade
70 grade
50 grade
10 grade
```

```text
A
B
C
D
```

Each test that fails goes on to the next. Note the `DROP`s: the mark
is copied for each test, and whichever branch is taken must leave the
stack the same, here empty.

## CASE

When a number picks one of several things, `CASE` is clearer than
nested `IF`s. Each `OF` compares the number with a value; `ENDOF` ends
that choice; anything left over is handled before `ENDCASE`, which
drops the number:

```forth
: day-name ( n -- )
  case
    1 of ." Monday" endof
    2 of ." Tuesday" endof
    3 of ." Wednesday" endof
    ." Some other day"
  endcase cr ;
2 day-name
3 day-name
9 day-name
```

```text
Tuesday
Wednesday
Some other day
```

## AND, OR and INVERT

Flags combine with `AND` (both true), `OR` (either true) and `INVERT`
(true becomes false and false true):

```forth
: teen? ( age -- flag )  dup 12 > swap 20 < and ;
15 teen? .
25 teen? .
15 teen? invert .
```

```text
-1
0
0
```

`TEEN?` needs the age twice, so it starts with `DUP`: `12 >` uses one
copy; `SWAP` brings the other to the top for `20 <`; `AND` joins the
two answers. (`WITHIN` does the same job: `age 13 20 within` is true
for 13 to 19.)

`AND`, `OR` and `INVERT` work on each of the 16 bits, which is why it
matters that true is all bits on: `-1 -1 and` is still -1.

## Words that choose for you

Some choices are common enough to have their own words: `ABS` (the
size of a number, without its sign), `NEGATE` (its sign changed), `MIN`
and `MAX` (the smaller or larger of two):

```forth
-7 abs .
7 negate .
3 9 min .
3 9 max .
```

```text
7
-7
3
9
```

With them, keeping a number in a range is one line:

```forth
: clamp ( n -- n' )  0 max 100 min ;   \ 0 to 100
150 clamp .
-20 clamp .
42 clamp .
```

```text
100
0
42
```

## Things to try

1. Write `POSITIVE?` ( n -- flag ), true for numbers above 0.
2. Write `LARGER` ( a b -- ) that prints the larger of two numbers,
   first with `IF ELSE THEN`, then with `MAX`.
3. Write `SIGN.` ( n -- ) that prints "negative", "zero" or
   "positive".
4. Make `DAY-NAME` know all seven days.
