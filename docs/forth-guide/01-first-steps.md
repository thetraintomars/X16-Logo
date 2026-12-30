# First steps

Forth is a programming language from around 1970, made by Chuck Moore
to control telescopes with very small computers. It is still used where
a program must be small and fast: in spacecraft, in the start-up code
of computers, in instruments. On the Commander X16 it is a good fit for
the same reasons, and it is fun: there is very little to learn before
you can do something, and the whole language is made of a few simple
ideas.

## Starting Forth

X16 Forth is two files, `FORTH.PRG` and `FORTH.BNK`, which must be
together on the SD card. At the X16's `READY.` prompt type

```
LOAD "FORTH.PRG"
RUN
```

The screen clears and Forth says hello. It is waiting for you, at its
prompt. After each line you type, Forth does what the line says and
then prints `ok` to show it is ready for more.

## Numbers and the stack

Type a number and press Return:

```forth
5
```

Nothing seems to happen, apart from `ok`. But Forth has kept the
number. It keeps numbers on a pile called the *stack*: each new number
goes on top. The word `.` (a full stop, said "dot") takes the number
from the top of the stack and prints it:

```forth
.
```

```text
5
```

Type several numbers, then several dots. The last number you typed
comes off first:

```forth
1 2 3 . . .
```

```text
3 2 1
```

Each thing on a line is separated by spaces: `1 2 3` is three numbers,
`123` is one. A dot with nothing on the stack is a mistake, and Forth
says so:

```forth error
.
```

```text
Stack empty
```

After a mistake Forth empties the stack and waits for the next line,
so you can just carry on.

## Arithmetic

To add two numbers, put them on the stack, then say what to do with
them:

```forth
2 3 + .
```

```text
5
```

`+` takes the top two numbers off the stack and puts their sum back;
`.` prints it. This way of writing, the numbers first and then what to
do with them, is how all of Forth works. It looks strange for a day or
two, and then it starts to feel natural: it is the order you would
press the keys on some calculators.

```forth
10 4 - .
6 7 * .
20 4 / .
```

```text
6
42
5
```

`-` takes the top number from the one under it, and `/` divides the
one under the top by the top. Forth's numbers here are whole numbers,
so `/` drops what doesn't divide: `7 2 /` is 3. `MOD` gives what is
left over:

```forth
7 2 / .
7 2 mod .
```

```text
3
1
```

Longer sums are a chain of these. To work out (2 + 3) × 4, add first,
then multiply what's on the stack by 4:

```forth
2 3 + 4 * .
```

```text
20
```

There are no brackets to worry about: the order you write things in is
the order they happen.

## Looking at the stack

`.S` shows everything on the stack without taking anything off: how
many numbers there are, in angle brackets, then the numbers, the top
one last.

```forth
1 2 3 .s
```

```text
<3> 1 2 3
```

It is the best way to see what is going on while you learn. Try `+`
now, and `.S` again:

```forth
+ .s
```

```text
<2> 1 5
```

The 2 and the 3 have become 5. Clear the stack with two dots before
going on:

```forth
. .
```

```text
5 1
```

## Printing words and lines

`CR` starts a new line, and `."` prints the text that follows it, up to
the next `"`. The space after `."` is needed (`."` is a word, like
every other) and isn't printed:

```forth
." Hello from Forth!" cr
." 2 + 2 is " 2 2 + . cr
```

```text
Hello from Forth!
2 + 2 is 4
```

## Mistakes

Forth only knows the words it has been taught. Anything else, it tells
you so:

```forth error
2 3 plus .
```

```text
plus isn't defined
```

Upper and lower case are the same to X16 Forth: `CR`, `cr` and `Cr` are
one word. This guide writes words in capitals in the text, so they
stand out, and in lower case in the examples, as you'll type them.

## Help

`HELP` and a word's name shows what the word does, its stack picture
and an example, from the [word reference](../forth-reference/README.md);
`HELP` alone lists the groups of words, and `HELP` and a number the
words in one group:

```forth norun
help dup
```

```text
DUP
DUP ( x -- x x )
Copies the top number.

  5 dup .s
  ; <2> 5 5
```

A long entry stops at each screenful with `-- more --`: Space shows
the next screenful, Return one more line, Q stops. `MORE` before any
word does the same for whatever it prints, such as `more words`.

HELP reads two files, FHELP.TXT and FHELP.IDX, which go on the SD card
beside FORTH.PRG.

## Things to try

1. Work out 17 × 23 with Forth.
2. What do `100 7 /` and `100 7 mod` give? Check: 7 × the first, plus
   the second, should be 100.
3. Put 1 2 3 4 on the stack and use `.S` after each `+` until one
   number is left.
4. Print your name and age on one line with `."` and `.`.
