# Your own words

Everything you have typed so far was forgotten as soon as it ran. The
real power of Forth is teaching it new words: once a word is defined,
it works exactly like the ones Forth started with, and new words can be
built from it in turn. A Forth program is just a set of words, each
made from smaller ones.

## Defining a word

A definition starts with `:` (a colon), then the new word's name, then
what it should do, and ends with `;`:

```forth
: square ( n -- n*n )  dup * ;
```

Nothing is printed except `ok`: Forth has learned the word, not run it.
Now `SQUARE` is as good as `DUP` or `+`:

```forth
7 square .
12 square .
```

```text
49
144
```

The part in brackets is a *comment*: Forth skips everything from `(`
to `)`. It doesn't change what the word does, but it says what the word
takes and leaves, in the stack picture style of the last chapter. Write
one for every word: it is the first thing anyone reading the word (you,
next week) needs to know. Like `."`, `(` is a word, so it needs a space
after it.

## Words made of words

A new word can use any word Forth knows, including your own:

```forth
: cube ( n -- n*n*n )  dup square * ;
: sum-of-squares ( a b -- a*a+b*b )  square swap square + ;
3 cube .
3 4 sum-of-squares .
```

```text
27
25
```

Look at `SUM-OF-SQUARES` with the stack in mind: it starts with `a b`;
`SQUARE` makes `a b*b`; `SWAP` makes `b*b a`; `SQUARE` makes `b*b a*a`;
`+` adds them. Short words that each do one thing, put together, are
the Forth way. A definition longer than a line or two is usually two
words waiting to be pulled apart.

Words can print, too:

```forth
: greet ( -- )  ." Hello! " ;
: greet-three ( -- )  greet greet greet cr ;
greet-three
```

```text
Hello! Hello! Hello!
```

## Comments to the end of a line

`\` (a backslash, then a space) is a comment to the end of the line,
handy for explaining a step:

```forth
\ conversions: everything in whole numbers
: feet>inches ( feet -- inches )  12 * ;
: inches>cm ( inches -- cm )  254 * 100 / ;   \ 2.54 cm an inch
5 feet>inches .
5 feet>inches inches>cm .
```

```text
60
152
```

Forth names can hold almost any character except a space: `FEET>INCHES`
is one word, read "feet to inches". The `>` in the middle is a common
Forth way of naming a conversion.

## Definitions over several lines

A definition can go on for several lines: Forth keeps reading until
the `;`. This is the same `CUBE` as before, laid out with a comment for
each step:

```forth
: cube ( n -- n*n*n )
  dup      \ n n
  square   \ n n*n
  * ;      \ n*n*n
2 cube .
```

```text
8
```

## Changing your mind

Defining a word again gives it a new meaning, from then on:

```forth
: greet ( -- )  ." Hi there! " ;
greet cr
```

```text
Hi there!
```

Words defined before the change keep the meaning they had when they
were made: they were compiled with the old `GREET`.

```forth
greet-three
```

```text
Hello! Hello! Hello!
```

To start again from a clean slate, use a *marker*. `MARKER` makes a
word that, when run, forgets itself and every word defined after it:

```forth
marker fresh
: twice ( n -- 2n )  2 * ;
5 twice .
fresh
```

```text
10
```

After `FRESH`, `TWICE` is gone:

```forth error
5 twice .
```

```text
twice isn't defined
```

`WORDS` lists every word Forth knows, the newest first. There are
several hundred, so it pauses each screenful: press a key to go on, or
Q to stop.

```forth norun
words
```

## Keeping your words

Words you type at the prompt last until Forth is switched off. To keep
them, put them in a file. X16 Forth has an editor for that: `EDIT`
followed by a file name opens it on the whole screen.

```forth norun
edit shapes.fs
```

Type the definitions in as you would at the prompt, one after another.
F2 saves the file and leaves the editor; F10 or Esc leaves without
saving; F1 shows `HELP` for the word the cursor is on (or, on an empty
line, the editor's keys). Back at the prompt, `INCLUDE` reads
a file and does everything in it, just as if you had typed it:

```forth file=convert.fs
\ convert.fs: conversions in whole numbers
: feet>inches ( feet -- inches )  12 * ;
: inches>cm ( inches -- cm )  254 * 100 / ;
: feet>cm ( feet -- cm )  feet>inches inches>cm ;
```

```forth
include convert.fs
6 feet>cm .
```

```text
182
```

So the usual way to work is: write words in a file with `EDIT`,
`INCLUDE` it, try the words at the prompt, then `EDIT` again to change
them. F8 in the editor does the first two at once: it saves the file,
leaves, and includes it. A `MARKER` at the top of the file lets it be
included again without the old words piling up.

## Things to try

1. Define `DOUBLE` ( n -- 2n ) and `QUADRUPLE` ( n -- 4n ) using
   `DOUBLE`.
2. Define `AVERAGE` ( a b -- avg ) and test it on a few pairs.
3. Write `MINUTES>SECONDS` and `HOURS>SECONDS`, the second using the
   first.
4. Make a file with `EDIT` holding the words from 1 to 3, `INCLUDE` it,
   and check they work.
