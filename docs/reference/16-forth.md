# 16. Forth

<!-- build: forth -->

Only in Logo with Forth inside, a separate version of X16 Logo
(ordinary Logo says it doesn't know how to FORTH). Forth is the X16
Forth language, with the words of part 1 of *Learning X16 Forth*,
SETPIXEL and PIXEL from its part 2, and words of its own for Logo's
arrays (ITEM@ and the rest, below); the end of this page lists how it
differs from X16 Forth on its own (FORTH.PRG).

Whole numbers cross between the two languages, -32768 to 65535, and
arrays, which Forth works on where they are (Arrays and Forth, below).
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
`FORTHDEFINE "name inputs` · `FORTHDEFINE "name [kinds]`
Makes the Forth word called name into a Logo procedure with that many
inputs (0 to 16), or one for each word in the list of kinds: NUMBER
or ARRAY, to say what each input is for (each goes to Forth as what
it is, whatever the list says). Its inputs go onto Forth's stack, the first deepest;
what the word leaves is the output: nothing, a number, or a list of
two or more, the deepest first. If the Forth word is defined again,
the procedure runs the new one. SAVE leaves these procedures out: run
FORTHLOAD and FORTHDEFINE again in a new session. ERALL leaves them
alone, as it does primitives. The procedure takes the place of a Logo
procedure of the same name; a primitive's name is an error ("count is
a primitive"). The Forth word can't see Logo's variables, nor its
caller's inputs: only what is on the stack. Forth's variables are
global, one shared by every call, whichever Logo procedure makes it.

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

## Arrays and Forth

An array given to a Forth word goes by reference: the word works on
the array itself, not a copy, and Logo sees what it changes. A
FORTHARRAY keeps its members in Forth's data space, and Forth is given
their address, for `@` and `!`: as fast as a Forth table. Any other
array (ARRAY, MDARRAY, LISTTOARRAY, `{}`) stays in Logo's memory, and
Forth is given a number that stands for it, for the ITEM words: 0.3
to 0.5 ms a member.

### FORTHARRAY
`FORTHARRAY size` · `(FORTHARRAY size origin)`
An array whose members are cells in Forth's data space, all 0 to
start: size a number, or a list of two or three, as MDARRAY's; origin
the first member's index (1 unless given). Logo's array commands work
on it as on any array, but a member can only be a whole number from
-32768 to 32767. Forth is given the first member's address, the rest
following a cell (2 bytes) apart, rows one after another. At most
12,288 members, and as many as Forth's data space has room for
("Forth: Data space full"). FORTHFREE gives the room back.

```logo
make "a fortharray 3
setitem 1 :a 7
show :a
forth "|: first! ( n addr -- ) ! ;|
forthdefine "first! [number array]
first! 5 :a
show :a
```
```text
{7 0 0}
{5 0 0}
```

Two dimensions, filled by Forth:

```logo
forth "|: nums ( addr -- ) 6 0 do|
forth "|i over ! cell+ loop drop ;|
forthdefine "nums [array]
make "m fortharray [2 3]
nums :m
show :m
print mditem [2 1] :m
```
```text
{{0 1 2} {3 4 5}}
3
```

```logo error
setitem 2 :a 2.5
```
```text
setitem doesn't like 2.5 as input
```

### FORTHFREE
`FORTHFREE array`
Gives a FORTHARRAY's room in Forth's data space back, for the next
FORTHARRAY, and empties the array, `{}`, in every name that holds it.
For two or three dimensions, the whole array, or one row of it. An
error for any other array, or one already freed. A Forth word that
kept the members' address must not use it again. (HERE doesn't come
back down: the room is kept for FORTHARRAY.)

```logo
make "b fortharray 100
forthfree :b
show :b
```
```text
{}
```

```logo error
forthfree :b
```
```text
forthfree doesn't like {} as input
```

### ITEM@, ITEM!
`ITEM@ ( arr i -- x )` · `ITEM! ( x arr i -- )`
Forth words, in Logo with Forth only: member i of a Logo array given
to the word, read or changed where it is. i counts from 0, whatever
the array's origin. A member must be a whole number, -32768 to 32767,
or an array (ITEM@ gives it, for the ITEM words again): else "Forth:
No such item, or not a whole number". For a FORTHARRAY, or anything
that isn't an array, "Forth: Not a Logo array": use `@` and `!`.

```logo
forth "|: mid ( arr -- x ) 1 item@ ;|
forthdefine "mid [array]
print mid {4 5 6}
forth "|: zap 0 swap 0 item! ;|
forthdefine "zap [array]
make "z {4 5 6}
zap :z
show :z
```
```text
5
{0 5 6}
```

### ITEMS
`ITEMS ( arr -- n )`
A Forth word, in Logo with Forth only: how many members a Logo array
has, as Logo's COUNT.

```logo
print (forthcall "items {4 5 6})
```
```text
3
```

### 2ITEM@, 2ITEM!, 3ITEM@, 3ITEM!
`2ITEM@ ( arr i j -- x )` · `2ITEM! ( x arr i j -- )` · `3ITEM@ ( arr i j k -- x )` · `3ITEM! ( x arr i j k -- )`
Forth words, in Logo with Forth only: ITEM@ and ITEM! for MDARRAY's
arrays of two and three dimensions, as MDITEM and MDSETITEM, each
index from 0.

```logo
make "g (mdarray [2 2] 0)
mdsetitem [1 0] :g 9
print (forthcall "2item@ :g 1 0)
```
```text
9
```

### ITEMS>CELLS, CELLS>ITEMS
`ITEMS>CELLS ( arr addr -- )` · `CELLS>ITEMS ( addr arr -- )`
Forth words, in Logo with Forth only: every member of a Logo array
copied to cells at addr, one after another, rows in order, or back
from them into the array. For an array a program already has: copy it
into a Forth table, work on the table at full speed, and copy it back.
The members must be whole numbers, -32768 to 32767.

```logo
forth "|create t 6 allot|
forth "|: out t items>cells ;|
forthdefine "out [array]
out {4 5 6}
forth "|t cell+ @ . cr|
forth "|: in t swap cells>items ;|
forthdefine "in [array]
make "k (array 3)
in :k
show :k
```
```text
5
{4 5 6}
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

**Words only here.** ITEM@, ITEM!, ITEMS, 2ITEM@, 2ITEM!, 3ITEM@,
3ITEM!, ITEMS>CELLS and CELLS>ITEMS, for Logo's arrays (above).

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
