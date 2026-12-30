# 10. Input, errors and the system

## Keys and lines

### `KEY`
`KEY ( -- c )`
Waits for a key and gives its character's number.

```forth norun
key .
```

### `KEY?`
`KEY? ( -- flag )`
True if a key is waiting, without taking it: for a game loop.

```forth norun
: wait-key ( -- )  begin key? until key drop ;
```

### `EKEY` `EKEY?` `EKEY>CHAR`
`EKEY ( -- x )` · `EKEY? ( -- flag )` · `EKEY>CHAR ( x -- c true | x false )`
The standard's names for any key press; on the X16 these are KEY and
KEY?, and every key is a character.

### `EMIT?`
`EMIT? ( -- flag )`
Can a character be printed now? Always true.

### `ACCEPT`
`ACCEPT ( addr max -- u )`
Reads a line typed at the keyboard into addr, at most max characters,
with the prompt's line editor; gives how many were typed.

```forth norun
create name 40 allot
." Your name? " name 40 accept  ." Hello, " name swap type
```

## Reading words

These read the line being interpreted (the input), for words that take
a name after them.

### `PARSE-NAME`
`PARSE-NAME ( "name" -- addr u )`
The next word of the input, skipping spaces before it.

```forth
: show-next ( "name" -- )  parse-name type ;
show-next hello
```
```text
hello
```

### `PARSE`
`PARSE ( c "text<c>" -- addr u )`
The input up to the character c.

```forth
: say ( "text;" -- )  [char] ; parse type ;
say all of this; cr
```
```text
all of this
```

### `WORD`
`WORD ( c "<c>text<c>" -- c-addr )`
The next word, ended by c, as a counted string (older Forths; use
PARSE-NAME).

### `SOURCE` `>IN` `SOURCE-ID`
`SOURCE ( -- addr u )` · `>IN ( -- addr )` · `SOURCE-ID ( -- id )`
The input line; the variable saying how far into it Forth has read;
where it comes from (0 the keyboard, -1 a string being EVALUATEd, else
a file's id).

### `REFILL`
`REFILL ( -- flag )`
Reads the next line of input (the keyboard's or the file's); false if
there is none.

In Logo with Forth: false at the end of FORTH's line (there is no next
line); in a FORTHLOAD file, the next line.

### `SAVE-INPUT` `RESTORE-INPUT`
`SAVE-INPUT ( -- xn ... x1 n )` · `RESTORE-INPUT ( xn ... x1 n -- flag )`
Keep the place in the input, and go back to it (false if it worked).

### `>NUMBER`
`>NUMBER ( ud addr u -- ud' addr' u' )`
Reads digits from a string onto a double number, stopping at the first
character that isn't a digit; gives what is left of the string.

```forth
0. s" 123abc" >number type d.
```
```text
abc123
```

## Time

### `MS`
`MS ( n -- )`
Waits n milliseconds.

```forth
100 ms
```

### `TIME&DATE`
`TIME&DATE ( -- sec min hour day month year )`
The X16's clock (the emulator's may not be set).

```forth norun
time&date . . . . . .
```
```text
2026 12 30 18 5 42
```

## Errors

### `CATCH` `THROW`
`CATCH ( xt -- 0 | n )` · `THROW ( n -- )`
CATCH runs a word: 0 if it ended normally, or the number given to
THROW (or a Forth error's own) if it stopped with an error, the stack
as it was. THROW with 0 does nothing; THROW with -2 (what CATCH gives
for ABORT") stops with that ABORT"'s message again, so a word can CATCH
an error, tidy up and pass it on.

```forth
: risky ( n -- )  0= if 99 throw then ." fine" cr ;
5 ' risky catch .
0 ' risky catch .
```
```text
fine
0
99
```

### `ABORT"`
`ABORT" text" ( flag -- )`
If the flag is true, stops with the text as the message (inside a
definition).

```forth
: check-age ( n -- )  0< abort" No negative ages" ;
```

```forth error
-1 check-age
```
```text
No negative ages
```

### `ABORT`
`ABORT ( -- )`
Stops everything and goes back to the prompt, the stacks emptied.

In Logo with Forth, a Logo error: "Forth: ABORT".

### `QUIT`
`QUIT ( -- )`
Goes back to the prompt, keeping the numbers on the stack.

In Logo with Forth, a Logo error: "Forth: QUIT".

## The system

### `BYE`
`BYE ( -- )`
Leaves Forth, back to BASIC.

In Logo with Forth: ends the line of Forth and goes back to Logo,
keeping the words.

### `HELP`
`HELP name ( -- )` · `HELP ( -- )` · `HELP n ( -- )`
X16 Forth's own: this reference, a word at a time, read from FHELP.TXT
and FHELP.IDX beside FORTH.PRG. HELP alone lists the groups, HELP and
a number a group's words. Long entries pause, as after MORE. In EDIT,
F1 gives HELP on the word at the cursor.

```forth
help ms
```
```text
MS
MS ( n -- )
Waits n milliseconds.

  100 ms
```
