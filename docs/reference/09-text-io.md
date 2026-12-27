# 9. Text in and out

Printing, reading the keyboard, and the text screen.

## Printing

### PRINT, PR
`PRINT thing` · `(PRINT a b ...)`
Prints its input and starts a new line. Lists print without their
outer brackets.

```logo
print [a [b c]]
(print "x "y 3)
```
```text
a [b c]
x y 3
```

### TYPE
`TYPE thing` · `(TYPE a b ...)`
Prints without starting a new line.

```logo
type "snow type "ball
print "
```
```text
snowball
```

### SHOW
`SHOW thing` · `(SHOW a b ...)`
Prints a list with its brackets, so you can see what it is.

```logo
show [a [b c]]
```
```text
[a [b c]]
```

### .IMPLIEDSHOW
`.IMPLIEDSHOW "true`
At the prompt, shows a value left over instead of saying
"You don't say what to do with". `"false` turns it off.

```logo
.impliedshow "true
3 + 4
```
```text
7
```

### MORE
`MORE`
Pages the next long output: Space for a page more, Return for a
line, STOP or Q to stop.

```logo norun
more print primitives
```

### PRINTDEPTHLIMIT, PRINTWIDTHLIMIT, FULLPRINTP
`make "printdepthlimit n` · `make "printwidthlimit n`
Variables that change printing: lists nested deeper, or members
after that many, print as `...`. `make "fullprintp "true` puts bars
round words that wouldn't read back as themselves.

```logo
make "printwidthlimit 2
print [a b c d]
```
```text
a b ...
```

## Reading

### READLIST, RL
`READLIST`
Waits for a line to be typed and outputs it as a list.

```logo norun
print [What is your name?]
make "name readlist
```

### READWORD, RW
`READWORD`
Waits for a line and outputs it as one word, spaces and all. A word
holds up to 255 characters: a longer line is an error, never cut
short.

### READRAWLINE
`READRAWLINE`
Like READWORD, but backslashes and bars are kept as typed.

### READCHAR, RC
`READCHAR`
Waits for one key and outputs it, without showing it.

```logo norun
print [Press a key]
make "k readchar
```

### READCHARS, RCS
`READCHARS n`
Waits for n keys and outputs them as a word; n is at most 255.

### KEYP, KEY?
`KEYP`
TRUE if a key is waiting to be read: for games that mustn't stop
and wait.

```logo norun
if keyp [make "k readchar]
```

## The text screen

### CLEARTEXT, CT
`CLEARTEXT`
Clears the text, leaving any drawing.

### CURSOR
`CURSOR`
Where the text cursor is: `[column row]`, from 0 at the top left.

### SETCURSOR
`SETCURSOR [column row]`
Moves the text cursor. The column and row are whole numbers written
plainly, as `10`: not `10.0`, `$A` or `%1010`.

```logo
cleartext
setcursor [10 2]
print "here
```
