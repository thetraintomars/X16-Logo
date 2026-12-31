# 16. Forth

<!-- build: forth -->

Only in Logo with Forth inside, a separate version of X16 Logo
(ordinary Logo says it doesn't know how to FORTH). Forth is the X16
Forth language, with the words of part 1 of *Learning X16 Forth*, and
SETPIXEL and PIXEL from its part 2; the end of this page lists how it
differs from X16 Forth on its own (FORTH.PRG).

Only whole numbers cross between the two languages, -32768 to 65535.
A mistake in Forth is a Logo error whose message starts with
`Forth:`, and CATCH "ERROR catches it. Ctrl+C stops a Forth word.

## Running Forth

### FORTH
`FORTH "|text|`
Runs a line of Forth, as if typed at Forth's prompt. The `|` bars keep
Logo from reading the Forth (in Logo `;` starts a comment). Numbers it
leaves stay on Forth's stack. At most 160 characters.

```logo
forth "|2 3 + . cr|
forth "|: sq ( n -- n*n ) dup * ;|
forth "|7 sq . cr|
```
```text
5
49
```

### FORTHLOAD
`FORTHLOAD "file`
Reads a file of Forth a line at a time, as if each were typed: Forth's
INCLUDE. A mistake stops it and says which line. Lines up to 159
characters.

```forth file=CUBE.FS
\ CUBE.FS: an example for FORTHLOAD
: cube ( n -- n*n*n )  dup dup * * ;
```

```logo
forthload "CUBE.FS
forth "|4 cube . cr|
```
```text
64
```

## Forth words as procedures

### FORTHDEFINE
`FORTHDEFINE "name inputs`
Makes the Forth word called name into a Logo procedure with that many
inputs (0 to 16). Its inputs go onto Forth's stack, the first deepest;
what the word leaves is the output: nothing, a number, or a list of
two or more, the deepest first. If the Forth word is defined again,
the procedure runs the new one. SAVE leaves these procedures out: run
FORTHLOAD and FORTHDEFINE again in a new session.

```logo
forthdefine "sq 1
print sq 12
print (sq 3) + (sq 4)
```
```text
144
25
```

SPLIT leaves two numbers, half of n and what is left over:

```logo
forth "|: split dup 2/ swap 1 and ;|
forthdefine "split 1
show split 7
```
```text
[3 1]
```

An input with decimals, or out of range, is an error:

```logo error
print sq 2.5
```
```text
Forth: sq doesn't like 2.5 as input
```

### FORTHCALL
`FORTHCALL "name` · `(FORTHCALL "name input1 input2 ...)`
Runs a Forth word by name, with its inputs, without making a
procedure: its output is as FORTHDEFINE's. Without round brackets it
takes no inputs. A little slower than a FORTHDEFINE procedure, which
finds the word once.

```logo
show (forthcall "sq 9)
show (forthcall "cube 3)
```
```text
81
27
```

```logo
forth "|: answer ( -- n ) 42 ;|
show forthcall "answer
```
```text
42
```

### FX
`FX n` · `(FX n scale)`
A Logo number as a Forth fixed-point number: n times 4096, rounded, so
that 4096 stands for 1.0 (*Learning X16 Forth*, chapter 18). Forth's
numbers are whole, so this is how a fraction goes to a FORTHDEFINE
procedure. With a scale, n times that instead: `(fx 12.5 100)` is
1250. An error if the answer is outside -32768 to 32767: in 4096ths,
-8 to just under 8. A library procedure, in Logo with Forth only.

```logo
print fx 1.5
print fx -0.75
print (fx 12.5 100)
```
```text
6144
-3072
1250
```

```logo error
print fx 9
```
```text
fx doesn't like 9 as input
```

### UNFX
`UNFX n` · `(UNFX n scale)`
The other way from FX: a Forth fixed-point number as a Logo decimal, n
divided by 4096, or by the scale given. A library procedure, in Logo
with Forth only.

```logo
print unfx 6144
print (unfx 1250 100)
forth "|: half ( n -- n/2 ) 2/ ;|
forthdefine "half 1
print unfx half fx 1.5
```
```text
1.5
12.5
0.75
```

## Help on Forth words

### FORTHHELP
`FORTHHELP "name` · `FORTHHELP` · `FORTHHELP n`
A Forth word's entry in the X16 Forth word reference, as HELP gives
Logo's: what it does, its stack picture and an example. FORTHHELP
alone lists the groups, FORTHHELP and a number a group's words. Put a
name with brackets in bars: `forthhelp "|[']|`. In EDITFILE, F1 on a
file whose name ends in .FS gives FORTHHELP on the word at the cursor.

```logo
forthhelp "swap
```
```text
SWAP
SWAP ( a b -- b a )
Swaps the top two numbers.

  1 2 swap .s
  ; <2> 2 1
```

## How it differs from X16 Forth

Forth inside Logo is X16 Forth's language, but it runs inside Logo
rather than on its own, so some of FORTH.PRG's words aren't there and
a few act differently. FORTHHELP's entries say so too.

**Words that aren't there.** Logo does those jobs:

- The X16's words, but for SETPIXEL and PIXEL: the screen, the turtle,
  sound and songs, joysticks and the mouse, sprites. Use Logo's
  commands for them, and Forth for the work in between.
- HELP: use FORTHHELP. MORE: use Logo's, before FORTH: `more forth
  "|words|`.
- EDIT and its EDIT- words: edit a Forth file with EDITFILE, then
  FORTHLOAD it.
- DIR, DIR", DIRS, FILES, CD, DOS, DOS", DOS-STATUS, DOS-MESSAGE: use
  Logo's DIR, DIRS, FILES and SETPREFIX.

**Memory.**

- No fast area: after FAST, anything that takes room (VARIABLE,
  CREATE, `,` ...) is "Data space full" until BANKED.
- No far memory: FAR-BUFFER: is "Data space full", FAR-UNUSED 0.
- About half the room for compiled words: 4 code banks, against
  FORTH.PRG's 8. Data space is the same 24 KB (UNUSED).
- Addresses differ from FORTH.PRG's (it compiles its EDIT and HELP at
  start-up), so HERE and the like print other numbers than the Forth
  guide shows.

**Running Forth.**

- There is no `ok` prompt: FORTH runs one line, at most 160 characters,
  and FORTHLOAD a file. Forth starts at the first of them.
- The stack, BASE, the words and even a definition not yet ended carry
  on from one FORTH to the next, as from line to line at Forth's
  prompt.
- REFILL gives false at the end of FORTH's line (there is no next
  line); in a FORTHLOAD file it reads the next line.

A definition over two FORTHs, and REFILL at the end of a line:

```logo
forth "|: half ( n -- n/2 )|
forth "|2/ ;|
forth "|9 half . refill . cr|
```
```text
4 0
```

- A mistake is a Logo error, its message starting `Forth:`, which CATCH
  "ERROR catches. QUIT and ABORT are errors too (`Forth: QUIT`). BYE
  ends the line of Forth and goes back to Logo, keeping the words.
- Ctrl+C stops a Forth word, and CATCH "ERROR doesn't catch it (as for
  Logo's own instructions).
- While a Forth word runs, or waits for a key, Logo's WHEN instructions
  wait for it to end.
- Forth prints on Logo's text screen (in SPLITSCREEN, its strip under
  the picture), and PAGE clears it.

**Files.**

- INCLUDE and Forth's file words work, and their names are in
  SETPREFIX's folder, as Logo's and FORTHLOAD's are (a name starting
  with `/` isn't). Names can be up to 248 characters with the folder.
- Forth's and Logo's open files share the X16's six: both can have
  files open at once, six in all. With six open, the next open fails
  in either (Logo: "I can't open file"; Forth: a nonzero ior), and
  CLOSEALL closes only Logo's.
