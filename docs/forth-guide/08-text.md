# Text

So far the only text has been `."` messages. This chapter is about
letters as data: printing them one at a time, keeping words and
sentences in memory, reading what someone types, and printing numbers
in columns, in other bases, or bigger than 16 bits allow.

## Characters

Every letter, digit and sign is a number: its *character code*. `EMIT`
( c -- ) prints the character with that code, and `CHAR` gives the code
of the next word's first letter:

```forth
char A .
65 emit 66 emit 67 emit cr
```

```text
65
ABC
```

Inside a definition, use `[CHAR]` instead of `CHAR` (it finds the code
when the word is compiled):

```forth
: dashes ( n -- )  0 ?do [char] - emit loop cr ;
20 dashes
```

```text
--------------------
```

`SPACE` prints one space and `SPACES` ( n -- ) several. Letters follow
each other in the codes, so the alphabet is a loop:

```forth
: alphabet ( -- )  [char] Z 1+ [char] A do i emit loop cr ;
alphabet
```

```text
ABCDEFGHIJKLMNOPQRSTUVWXYZ
```

## Strings

A string in Forth is two numbers on the stack: the address of its first
character, and how many characters it has. `S"` makes one from the text
that follows, up to the next `"`, and `TYPE` ( addr len -- ) prints one:

```forth
s" Hello, world" type cr
s" Hello, world" . drop
```

```text
Hello, world
12
```

`S"` works at the prompt and in definitions:

```forth
: greeting ( -- addr len )  s" Good morning" ;
greeting type cr
greeting nip .
```

```text
Good morning
12
```

Because a string is just an address and a length, cutting it up is
arithmetic. `/STRING` ( addr len n -- addr+n len-n ) leaves off the
first n characters, and taking less off the length keeps the start:

```forth
greeting 5 /string type cr
greeting 4 nip type cr
```

```text
morning
Good
```

(`4 NIP` swaps the length 12 for 4: the first four characters.)

`COMPARE` ( a1 n1 a2 n2 -- result ) compares two strings: 0 if they are
the same, -1 if the first comes earlier in the alphabet, 1 if later:

```forth
s" apple" s" apple" compare .
s" apple" s" banana" compare .
```

```text
0
-1
```

## Strings in memory

`S"` text is kept for a while only. To keep a string, copy it into
memory of your own with `MOVE`, and keep its length too:

```forth
create name-buf 20 allot
variable name-len
: name! ( addr len -- )  20 min dup name-len !  name-buf swap move ;
: name@ ( -- addr len )  name-buf name-len @ ;
s" Ada" name!
name@ type cr
```

```text
Ada
```

## What can change

In Forth, anything in memory can change: a string is only an address
and a length, and `C!`, `MOVE` or `FILL` can write over any of its
characters, just as they can any table made with `CREATE`. Nothing is
locked. (In X16 Logo it's the other way round: a word never changes,
and only arrays do. Chapter 19 says more.)

That includes the text of an `S"` inside a definition. It is kept in
data space when the word is compiled, so changing it changes the word:

```forth
: pet ( -- addr len )  s" cat" ;
pet type cr
char b pet drop c!
pet type cr
```

```text
cat
bat
```

The Forth standard says a program shouldn't do this (other Forths may
keep such text where it can't be changed), so copy a string into a
buffer of your own, as `NAME!` does, before changing it.

At the prompt, `S"` text lasts only a little while. X16 Forth keeps
it in one of two buffers, used in turn, so a third `S"` writes over
the first:

```forth
s" one" s" two" s" three"
2drop 2drop type cr
```

```text
thr
```

The first string's address now holds the start of "three", and its
length is still 3. Keep what you need with `MOVE` straight away.

Two words sharing a table share its changes too: if `SCORES` and
`HIGH` both read the same `CREATE`d table, a `!` through either is
seen by both, as two Logo names sharing one array. The only thing
that can't change once made is a `CONSTANT`, whose number is built
into every word that uses it (a `VALUE` changes with `TO`).

## Reading what someone types

`ACCEPT` ( addr max -- len ) reads a line from the keyboard into memory
at addr, at most max characters, and gives how many were typed:

```forth
create line 40 allot
: ask-name ( -- )  ." What is your name? " line 40 accept  line swap name! ;
: hello ( -- )  ." Hello, " name@ type ." !" cr ;
ask-name hello
```

<!-- input: Grace -->

```text
What is your name? Grace
Hello, Grace!
```

## Numbers in columns

`.` prints a number with a space after it, as wide as it needs. `.R` (
n width -- ) prints it at the right of a column `width` characters
wide, so numbers line up:

```forth
: column ( -- )  6 1 do i i * i * 6 .r cr loop ;
column
```

```text
     1
     8
    27
    64
   125
```

## Other bases

Numbers are printed in *base* 10 unless you say otherwise. `HEX` changes
to base 16, the X16's favourite (addresses, colours, characters), and
`DECIMAL` changes back. Numbers typed are read in the same base:

```forth
255 hex . decimal
hex ff decimal .
```

```text
FF
255
```

`BASE` is the variable that holds the base, so any base works, binary
for example:

```forth
: .bin ( n -- )  base @ swap  2 base !  .  base ! ;
10 .bin
255 .bin
```

```text
1010
11111111
```

`.BIN` saves the old base on the stack, prints, and puts it back:
words that change `BASE` should always put it back, or every number
after them looks wrong.

## Pictured numbers

For a number printed in a pattern, Forth builds the digits from the
right: `<#` starts, `#` adds one digit, `#S` the rest, `HOLD` ( c -- )
adds a character, and `#>` finishes, leaving a string for `TYPE`. They
work on double numbers (below), so put a 0 above a single one first:

```forth
: .2 ( n -- )  0 <# # # #> type ;
: mm:ss ( seconds -- )  60 /mod .2 [char] : emit .2 ;
125 mm:ss cr
3599 mm:ss cr
```

```text
02:05
59:59
```

`.2` always prints two digits. `MM:SS` divides by 60 (`/MOD` gives the
remainder and the quotient, the quotient on top): minutes, a colon,
seconds.

## Double numbers

A *double number* is two cells, 32 bits: up to about 2 billion. Type
one with a full stop in it, and print it with `D.`:

```forth
86400. d.
```

```text
86400
```

`M*` ( n1 n2 -- d ) multiplies two single numbers into a double, so a
big answer isn't lost, and `D+` adds two doubles. The seconds in a day,
which went wrong in chapter 6, come out right:

```forth
60 24 * 60 m* d.
60 24 * 60 m* 365 1 m*/ d.
```

```text
86400
31536000
```

`M*/` ( d n1 n2 -- d ) multiplies a double by n1 and divides by n2,
here 365 days a year.

## Things to try

1. Print a box of `#` characters 10 wide and 4 high with `EMIT` and
   loops.
2. Write `INITIALS` ( -- ) that asks for a first and a last name and
   prints their first letters.
3. Print the numbers 0 to 15 in a column with their hex beside them.
4. Write `.TIME` ( seconds -- ) that prints hours, minutes and seconds
   as `1:02:05`.
