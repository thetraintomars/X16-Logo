# 4. Double numbers

A double number takes two cells, the high cell on top: 32 bits,
-2147483648 to 2147483647. A number typed with a full stop in it, such
as `100000.` or `1.5`, is read as a double (the full stop's place
doesn't matter).

## Making and printing

### `D.`
`D. ( d -- )`
Prints a double number and a space.

```forth
123456. d.
```
```text
123456
```

### `D.R`
`D.R ( d width -- )`
Prints it right-aligned in width characters.

```forth
42. 6 d.r
```
```text
    42
```

### `D>S`
`D>S ( d -- n )`
A double as a single number (if it fits).

```forth
-7. d>s .
```
```text
-7
```

`S>D` makes a single number a double (group 2).

## Arithmetic

### `D+` `D-`
`D+ ( d1 d2 -- d )` · `D- ( d1 d2 -- d )`
Add, subtract.

```forth
100000. 50000. d+ d.  1. 100000. d- d.
```
```text
150000 -99999
```

### `M+`
`M+ ( d n -- d )`
Adds a single number to a double (n signed).

```forth
70000. 5 m+ d.
```
```text
70005
```

### `DNEGATE` `DABS`
`DNEGATE ( d -- -d )` · `DABS ( d -- ud )`
Change the sign; take it away.

```forth
5. dnegate d.  -5. dabs d.
```
```text
-5 5
```

### `D2*` `D2/`
`D2* ( d -- d*2 )` · `D2/ ( d -- d/2 )`
Double, halve.

```forth
100000. d2* d.  -5. d2/ d.
```
```text
200000 -3
```

### `DMIN` `DMAX`
`DMIN ( d1 d2 -- d )` · `DMAX ( d1 d2 -- d )`
The smaller, the larger.

```forth
70000. 80000. dmax d.
```
```text
80000
```

## Comparing

### `D=` `D<` `DU<`
`D= ( d1 d2 -- flag )` · `D< ( d1 d2 -- flag )` · `DU< ( ud1 ud2 -- flag )`
Equal; less than, signed; less than, unsigned.

```forth
70000. 70000. d= .  -1. 1. d< .  -1. 1. du< .
```
```text
-1 -1 0
```

### `D0=` `D0<`
`D0= ( d -- flag )` · `D0< ( d -- flag )`
Is it 0; is it negative.

```forth
0. d0= .  -70000. d0< .
```
```text
-1 -1
```

## Keeping them

### `2CONSTANT` `2VARIABLE` `2VALUE`
`2CONSTANT name ( d -- )` · `2VARIABLE name ( -- )` · `2VALUE name ( d -- )`
CONSTANT, VARIABLE and VALUE for a double (or any pair). A 2VARIABLE
is read with `2@` and set with `2!` (group 5); a 2VALUE is changed
with `TO`.

```forth
1000000. 2constant million
2variable total  million total 2!
total 2@ 1. d+ d.
0. 2value best  70000. to best  best d.
```
```text
1000001
70000
```

### `2LITERAL`
`2LITERAL ( d -- )`
Inside a definition, compiles the double from the stack (worked out
while compiling, in `[ ]`).

```forth
: big ( -- d )  [ 60000. 60000. d+ ] 2literal ;
big d.
```
```text
120000
```
