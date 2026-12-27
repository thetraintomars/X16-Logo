# 1. Numbers

Arithmetic, maths, random numbers and bits. Numbers are whole numbers
or decimals; `3 + 4` and `sum 3 4` are the same.

A number can be written as a whole number (`42`, `-7`), a decimal
(`3.5`, `.25`) or with an exponent (`1e3` is 1000). Whole numbers can
also be written in hex with `$` or in binary with `%`, as X16 BASIC
writes them: `$FF` and `$ff` are 255, `%1010` is 10, and `-$10` is
-16. They hold up to 32 bits, so `$80000000` to `$FFFFFFFF` are the
negative numbers, as the bitwise operations see them: `$FFFFFFFF` is
-1. A number keeps the way it was written until arithmetic uses it, as
any number does: `print "$FF` shows `$FF`, `print $FF + 0` shows 255,
and `$FF = 255` is TRUE. HEX and BIN (below) write a number this way.
A quoted word that
reads as a number is that number: `"7 + 1` is 8. Whole numbers go
from -2147483648 to 2147483647 (`$80000000` to `$7FFFFFFF`); past
either end a result becomes a decimal. Typed in decimal, -2147483648
itself is read as minus 2147483648, which is past the top, so it
becomes a decimal and loses its last digits: write it as `$80000000`
or `-2147483647 - 1` to keep it exact.
Decimals keep about 7 significant digits (Logo prints 6) and go up to
about 3.4e38: a result past that is an error, `Number too big`, as
`exp 100` is. Where an input must
be a whole number, such as a count, a colour, or a turtle or shape
number, any of these will do if its value is whole: `repeat 2`,
`repeat "2` and `repeat 2.0` all work, and `repeat 2.5` is an error.
The same goes for the numbers inside a list input, such as SETPOS's
`[10.5 20]` or SETPALETTE's `[50.0 50 100]`. A quote mark inside a
list is part of the word, so `[10 "20]` isn't two numbers.

A few inputs are stricter. The bitwise operations (BITAND and the
rest) take only numbers written without a decimal point, as in
UCBLogo: `bitand $F0 3` works, `bitand 6.0 3` is an error. The numbers
inside SETCURSOR's and SETENVELOPE's lists must be written plainly, as
`2`: `setcursor [2.0 1]` and `setcursor [$2 1]` are errors.
DEFTILE's rows can be written in hex and binary too (chapter 12).

## Arithmetic

### +, SUM
`a + b` · `SUM a b` · `(SUM a b c ...)`
Adds numbers.

```logo
print 3 + 4
print (sum 1 2 3 4)
```
```text
7
10
```

### -, DIFFERENCE
`a - b` · `DIFFERENCE a b`
Takes b away from a. A minus sign straight before a number or `:name`
makes it negative: `5 -2` is two numbers, `5 - 2` is 3.

```logo
print 10 - 4
print difference 10 4
```
```text
6
6
```

### MINUS
`MINUS n`
Outputs n with its sign changed.

```logo
print minus 5
print minus -3
```
```text
-5
3
```

### *, PRODUCT
`a * b` · `PRODUCT a b` · `(PRODUCT a b c ...)`
Multiplies numbers.

```logo
print 6 * 7
print (product 2 3 4)
```
```text
42
24
```

### /, QUOTIENT
`a / b` · `QUOTIENT a b` · `(QUOTIENT n)`
Divides a by b. The answer can be a decimal. `(QUOTIENT n)` is 1 / n.

```logo
print 7 / 2
print quotient 12 4
```
```text
3.5
3
```

### REMAINDER
`REMAINDER a b`
What is left over when a is divided by b, with the sign of a.

```logo
print remainder 17 5
print remainder -17 5
```
```text
2
-2
```

### MODULO
`MODULO a b`
Like REMAINDER, but with the sign of b: handy for counting round in
a circle.

```logo
print modulo -17 5
print modulo 17 5
```
```text
3
2
```

### INT
`INT n`
The whole-number part of n, dropping what is after the point.

```logo
print int 3.9
print int -3.9
```
```text
3
-3
```

### ROUND
`ROUND n`
n rounded to the nearest whole number.

```logo
print round 3.5
print round 2.4
```
```text
4
2
```

### ABS
`ABS n`
n without its sign.

```logo
print abs -7
```
```text
7
```

### SQRT
`SQRT n`
The square root of n.

```logo
print sqrt 16
print sqrt 2
```
```text
4
1.41421
```

### POWER
`POWER a b`
a to the power b.

```logo
print power 2 10
```
```text
1024
```

## Random numbers

### RANDOM
`RANDOM n` · `(RANDOM start end)`
A random whole number from 0 to n - 1, or from start to end.

```logo
print random 6
print (random 1 6)
```

### RERANDOM
`RERANDOM` · `(RERANDOM seed)`
Starts the random numbers again. With a seed, the same seed always
gives the same numbers, which helps when testing.

```logo
(rerandom 42)
make "a random 1000
(rerandom 42)
print :a = random 1000
```
```text
true
```

## Maths

### SIN, COS
`SIN degrees` · `COS degrees`
Sine and cosine of an angle in degrees.

```logo
print sin 30
print cos 60
```
```text
0.5
0.5
```

### ARCTAN
`ARCTAN n` · `(ARCTAN x y)`
The angle, in degrees, whose tangent is n. With two inputs, the angle
of the point (x, y) from the x axis.

```logo
print arctan 1
print (arctan -1 0)
```
```text
45
180
```

### RADSIN, RADCOS, RADARCTAN
`RADSIN radians` · `RADCOS radians` · `RADARCTAN n` · `(RADARCTAN x y)`
SIN, COS and ARCTAN in radians instead of degrees.

```logo
print radcos 0
```
```text
1
```

### EXP, LN, LOG10
`EXP n` · `LN n` · `LOG10 n`
e to the power n, the natural log, and the log to base 10.

```logo
print log10 1000
print ln exp 2
```
```text
3
2
```

### FORM
`FORM number width places`
The number as a word at least width characters wide, with that many
places after the point: for lining numbers up in columns.

```logo
print form 3.14159 8 2
print form 7 3 0
```
```text
    3.14
  7
```

## Bits

### BITAND, BITOR, BITXOR
`BITAND a b` · `(BITAND a b c ...)`
Combine the bits of whole numbers: BITAND keeps the bits on in both,
BITOR those on in either, BITXOR those on in just one. BITOR and
BITXOR take inputs the same way.

```logo
print bitand 12 10
print bitor 12 10
print bitxor 12 10
```
```text
8
14
6
```

### BITNOT
`BITNOT n`
Every bit of n turned over.

```logo
print bitnot 0
```
```text
-1
```

### ASHIFT, LSHIFT
`ASHIFT n places` · `LSHIFT n places`
Shift the bits of n left by that many places, or right if places is
negative. ASHIFT keeps the sign when it shifts right; LSHIFT brings in
zeros.

```logo
print ashift 1 4
print ashift -16 -2
print lshift 16 -2
```
```text
16
-4
4
```

### HEX, BIN
`HEX n` · `(HEX n width)` · `BIN n` · `(BIN n width)`
n written as a hex (`$`) or binary (`%`) number, a word that reads
back as the same number. A negative n shows as its 32 bits. The width
pads with zeros, up to 8 hex digits or 32 binary ones.

```logo
print hex 255
print (hex 255 4)
print bin 5
print (bin 5 8)
print hex -1
print (hex 255) = 255
```
```text
$FF
$00FF
%101
%00000101
$FFFFFFFF
true
```

## Library maths

### ARCSIN, ARCCOS
`ARCSIN n` · `ARCCOS n`
The angle, in degrees, whose sine or cosine is n (-1 to 1).
(Library.)

```logo
print arcsin 0.5
print arccos 0.5
```
```text
30
60
```

### ISEQ
`ISEQ from to`
A list of the whole numbers from one to the other. (Library.)

```logo
show iseq 3 6
```
```text
[3 4 5 6]
```

### RSEQ
`RSEQ from to count`
A list of that many numbers, evenly spaced. (Library.)

```logo
show rseq 0 1 5
```
```text
[0 0.25 0.5 0.75 1]
```
