# 8. Defining words and the compiler

Making new words, words that make words, and words that run while
others are compiled.

## Definitions

### `:` `;`
`: name ( -- ) ... ;`
`:` starts a new word called name, compiling the words after it; `;`
ends it. Words are compiled into the X16's own machine code.

```forth
: square ( n -- n*n )  dup * ;
7 square .
```
```text
49
```

### `:NONAME`
`:NONAME ( -- xt ) ... ;`
A definition with no name: `;` leaves its execution token.

```forth
:noname ( -- )  ." no name" cr ; execute
```
```text
no name
```

### `(` `\`
`( comment)` · `\ comment`
Comments: `(` skips up to `)` (on later lines too, in a file); `\`
skips the rest of the line. Stack pictures are comments.

### `IMMEDIATE`
`IMMEDIATE ( -- )`
Makes the newest word run even while a definition is being compiled.

```forth
: now ( -- )  ." [now] " ; immediate
: later ( -- )  now ." later" cr ;
later
```
```text
[now]
later
```

## Words as numbers

### `'` `[']`
`' name ( -- xt )` · `['] name ( -- xt )`
The execution token of a word, a number that stands for it, without
running it. Inside a definition use `[']`.

### `EXECUTE`
`EXECUTE ( xt -- )`
Runs a word from its token.

```forth
: hi ( -- )  ." hi" cr ;
' hi execute
: hi-twice ( -- )  ['] hi dup execute execute ;
hi-twice
```
```text
hi
hi
hi
```

### `DEFER` `IS` `ACTION-OF`
`DEFER name ( -- )` · `IS name ( xt -- )` · `ACTION-OF name ( -- xt )`
A word whose action is set, and changed, later: words that use it get
whatever it does at the time.

```forth
defer greet
: hello ( -- )  ." hello" cr ;
' hello is greet
greet
action-of greet ' hello = .
```
```text
hello
-1
```

### `DEFER!` `DEFER@`
`DEFER! ( xt xt-defer -- )` · `DEFER@ ( xt-defer -- xt )`
IS and ACTION-OF given the deferred word's own token.

### `SYNONYM`
`SYNONYM new old ( -- )`
Another name for a word.

```forth
synonym copy dup
5 copy .s
```
```text
<2> 5 5
```

## Words that make words

### `DOES>`
`DOES> ( -- addr )`
In a defining word (group 5 has CREATE), CREATE makes the new word, the words before DOES>
set up its memory, and the words after DOES> are what the new word
does, with the address of its memory on the stack.

```forth
: counter ( "name" -- )
  create 0 ,  does> ( -- n ) dup @ 1+ dup rot ! ;
counter clicks
clicks . clicks . clicks .
```
```text
1 2 3
```

### `>BODY`
`>BODY ( xt -- addr )`
The memory of a word made by CREATE, from its token.

```forth
create box 99 ,
' box >body @ .
```
```text
99
```

## The compiler

### `STATE`
`STATE ( -- addr )`
A variable: not 0 while compiling.

```forth
state ? cr
```
```text
0
```

### `[` `]`
`[ ( -- )` · `] ( -- )`
Inside a definition, `[` goes back to running words as they are read;
`]` goes on compiling.

### `LITERAL`
`LITERAL ( x -- )`
Compiles the number on the stack: with `[ ]`, a sum worked out once,
while compiling.

```forth
: minutes ( -- n )  [ 60 24 * ] literal ;
minutes .
```
```text
1440
```

### `POSTPONE`
`POSTPONE name ( -- )`
In an immediate word, compiles name into the word being defined,
instead of running it now.

```forth
: unless ( flag -- )  postpone 0= postpone if ; immediate
: warn ( n -- )  0> unless ." not positive" cr then ;
-2 warn
```
```text
not positive
```

### `COMPILE,`
`COMPILE, ( xt -- )`
Compiles the word whose token is on the stack.

### `[COMPILE]`
`[COMPILE] name ( -- )`
Compiles an immediate word instead of running it (older Forths; use
POSTPONE).

### `SLITERAL`
`SLITERAL ( addr u -- )`
Compiles a string, which the word then gives as address and length.

### `EVALUATE`
`EVALUATE ( addr u -- )`
Runs a string as if it were typed.

```forth
s" 3 4 + ." evaluate
```
```text
7
```

### `AHEAD` `CS-PICK` `CS-ROLL`
`AHEAD ( -- )` · `CS-PICK ( u -- )` · `CS-ROLL ( u -- )`
For making new control words: AHEAD is a jump always taken, ended by
THEN; CS-PICK and CS-ROLL work on the stack of IFs and BEGINs being
compiled.

## Compiling only some of the time

### `[IF]` `[ELSE]` `[THEN]`
`[IF] ( flag -- ) ... [ELSE] ... [THEN]`
Like IF, but while reading: the words in the part not chosen are
skipped, not compiled. Works at the prompt and in files.

```forth
1 [if] ." one" [else] ." two" [then] cr
```
```text
one
```

### `[DEFINED]` `[UNDEFINED]`
`[DEFINED] name ( -- flag )` · `[UNDEFINED] name ( -- flag )`
Is there a word called name? For [IF].

```forth
[defined] dup . [undefined] nosuchword .
```
```text
-1 -1
```

## The dictionary

### `WORDS`
`WORDS ( -- )`
Lists every word, the newest first.

### `MARKER`
`MARKER name ( -- )`
Makes name, which forgets itself and every word made after it, and
gives their memory back.

```forth
marker clean-up
: temp ( -- )  ." temporary" ;
clean-up
[defined] temp .
```
```text
0
```

### `FIND`
`FIND ( c-addr -- c-addr 0 | xt 1 | xt -1 )`
Looks up a counted string (group 9): 0 if there's no such word, else
its token and 1 (immediate) or -1.

```forth
: dup-name ( -- c-addr )  c" dup" ;
dup-name find nip .
```
```text
-1
```

### `ENVIRONMENT?`
`ENVIRONMENT? ( addr u -- false | value true )`
Asks about this Forth, by the standard's names. X16 Forth answers
none of them: it always gives false.

```forth
s" MAX-N" environment? .
```
```text
0
```
