# 9. Text and numbers out

A string is kept as two numbers on the stack, its address and its
length (`addr u`). A *counted string* is one address, whose first byte
is the length.

## Printing

### `EMIT`
`EMIT ( c -- )`
Prints one character, by its number.

```forth
72 emit 105 emit
```
```text
Hi
```

### `TYPE`
`TYPE ( addr u -- )`
Prints a string.

```forth
s" Hello" type
```
```text
Hello
```

### `CR` `SPACE` `SPACES`
`CR ( -- )` · `SPACE ( -- )` · `SPACES ( n -- )`
A new line; a space; n spaces.

```forth
." a" 3 spaces ." b" cr ." c"
```
```text
a   b
c
```

### `."`
`." text" ( -- )`
Prints the text up to the next `"`.

```forth
." Hello, X16"
```
```text
Hello, X16
```

### `.(`
`.( text) ( -- )`
Prints the text at once, even while compiling: for messages from a
file as it loads.

### `PAGE`
`PAGE ( -- )`
Clears the text screen.

### `MORE`
`MORE ( -- )`
X16 Forth's own, as X16 Logo's: what is printed until the next prompt
pauses at each screenful, at `-- more --`: Space for a page more,
Return for a line more, Q (or Esc, or STOP) to stop the word printing.

```forth norun
more words
```

### `AT-XY`
`AT-XY ( x y -- )`
Moves the text cursor to column x, row y (from 0).

## Printing numbers

### `.` `U.`
`. ( n -- )` · `U. ( u -- )`
Prints a number and a space, signed or unsigned.

```forth
-1 .  -1 u.
```
```text
-1 65535
```

### `.R` `U.R`
`.R ( n width -- )` · `U.R ( u width -- )`
Prints a number right-aligned in width characters, no space after:
for columns.

```forth
5 4 .r 123 4 .r
```
```text
   5 123
```

`D.` and `D.R` print doubles (group 4); `.S` the stack (group 1).

### `BASE` `HEX` `DECIMAL`
`BASE ( -- addr )` · `HEX ( -- )` · `DECIMAL ( -- )`
BASE is the variable holding the number base for printing and
reading; HEX sets it to 16, DECIMAL to 10. `$FF` and `#255` are hex
and decimal whatever the base, `%101` binary.

```forth
255 hex . decimal  5 2 base ! . decimal  $10 .
```
```text
FF 101 16
```

## Number pictures

A *pictured number* is made from the right, digit by digit, from a
double number, between `<#` and `#>`.

### `<#` `#` `#S` `#>`
`<# ( -- )` · `# ( ud -- ud )` · `#S ( ud -- 0 0 )` · `#> ( ud -- addr u )`
Start; add one digit; add the rest of the digits; end, giving the
string.

```forth
: .money ( pence -- )  0 <# # # [char] . hold #s #> type ;
1234 .money
```
```text
12.34
```

### `HOLD` `HOLDS` `SIGN`
`HOLD ( c -- )` · `HOLDS ( addr u -- )` · `SIGN ( n -- )`
Add a character, or a string, to the picture; SIGN adds a minus sign
if n is negative.

```forth
: .signed ( n -- )  dup abs 0 <# #s rot sign #> type ;
-42 .signed
```
```text
-42
```

## Making strings

### `S"` `S\"`
`S" text" ( -- addr u )` · `S\" text" ( -- addr u )`
A string. In S\", `\n` is a new line, `\"` a quote, `\\` a backslash,
`\xHH` any character.

```forth
s\" say \"hi\"" type
```
```text
say "hi"
```

### `C"`
`C" text" ( -- c-addr )`
A counted string (in a definition).

### `COUNT`
`COUNT ( c-addr -- addr u )`
A counted string as address and length.

```forth
: name ( -- c-addr )  c" Ada" ;
name count type
```
```text
Ada
```

### `CHAR` `[CHAR]`
`CHAR c ( -- n )` · `[CHAR] c ( -- n )`
The number of the next word's first character; inside a definition
use [CHAR].

```forth
char A .
```
```text
65
```

### `BL`
`BL ( -- 32 )`
A space's number.

## Working with strings

### `/STRING`
`/STRING ( addr u n -- addr+n u-n )`
Cuts n characters off the front.

```forth
s" Forth" 2 /string type
```
```text
rth
```

### `-TRAILING`
`-TRAILING ( addr u -- addr u' )`
Leaves off spaces at the end.

```forth
s" hi   " -trailing type ." |"
```
```text
hi|
```

### `COMPARE`
`COMPARE ( addr1 u1 addr2 u2 -- n )`
0 if the two strings are the same, -1 if the first comes first in
order, 1 if after.

```forth
s" apple" s" banana" compare .  s" pie" s" pie" compare .
```
```text
-1 0
```

### `SEARCH`
`SEARCH ( addr1 u1 addr2 u2 -- addr3 u3 flag )`
Looks for the second string in the first: true and the rest of the
first from where it is, or false and the first unchanged.

```forth
s" hello world" s" wor" search . type
```
```text
-1 world
```

### `SUBSTITUTE` `REPLACES` `UNESCAPE`
`SUBSTITUTE ( addr1 u1 addr2 u2 -- addr2 u3 n )` · `REPLACES ( text u name u -- )` · `UNESCAPE ( addr1 u1 addr2 -- addr2 u2 )`
Text with `%name%` parts filled in: REPLACES sets what a name stands
for, SUBSTITUTE copies a string to a buffer with the names replaced
(n is how many were, negative for an error). UNESCAPE doubles every %.

```forth
s" Ada" s" who" replaces
s" Hello, %who%!" pad 80 substitute drop type
```
```text
Hello, Ada!
```
