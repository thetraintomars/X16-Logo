# 16. Forth

<!-- build: forth -->

Only in Logo with Forth inside, a separate version of X16 Logo
(ordinary Logo says it doesn't know how to FORTH). Forth is the X16
Forth language, with the words of part 1 of *Learning X16 Forth*, and
SETPIXEL and PIXEL from its part 2.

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
