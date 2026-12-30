# 2. Arithmetic

Numbers are cells: 16 bits, -32768 to 32767 signed, or 0 to 65535
unsigned (the same bits). Arithmetic wraps round past the ends without
an error. Division by zero is an error.

## The four sums

### `+`
`+ ( a b -- a+b )`
Adds.

```forth
3 4 + .
```
```text
7
```

### `-`
`- ( a b -- a-b )`
Takes b from a.

```forth
10 4 - .
```
```text
6
```

### `*`
`* ( a b -- a*b )`
Multiplies.

```forth
6 7 * .
```
```text
42
```

### `/`
`/ ( a b -- a/b )`
Divides, a whole number, rounded towards 0 (X16 Forth divides
*symmetric*, as SM/REM: FM/MOD rounds down instead).

```forth
17 5 / .  -17 5 / .
```
```text
3 -3
```

### `MOD`
`MOD ( a b -- remainder )`
What is left over after dividing; it has a's sign.

```forth
17 5 mod .  -17 5 mod .
```
```text
2 -2
```

### `/MOD`
`/MOD ( a b -- remainder quotient )`
Both at once.

```forth
17 5 /mod . .
```
```text
3 2
```

### `*/`
`*/ ( a b c -- a*b/c )`
Multiplies then divides, keeping the product as a double number in
between, so it can't overflow: the way to scale by a fraction.

```forth
20000 3 4 */ .
```
```text
15000
```

### `*/MOD`
`*/MOD ( a b c -- remainder quotient )`
The same, with the remainder.

```forth
10 10 7 */mod . .
```
```text
14 2
```

## Small steps

### `1+` `1-`
`1+ ( n -- n+1 )` · `1- ( n -- n-1 )`
Adds or takes away 1.

```forth
5 1+ .  5 1- .
```
```text
6 4
```

### `2*` `2/`
`2* ( n -- n*2 )` · `2/ ( n -- n/2 )`
Doubles, or halves (rounding down), by shifting the bits.

```forth
21 2* .  -7 2/ .
```
```text
42 -4
```

### `NEGATE`
`NEGATE ( n -- -n )`
Changes the sign.

```forth
5 negate .
```
```text
-5
```

### `ABS`
`ABS ( n -- u )`
The number without its sign.

```forth
-5 abs .
```
```text
5
```

### `MIN` `MAX`
`MIN ( a b -- smaller )` · `MAX ( a b -- larger )`
The smaller or larger of two.

```forth
3 8 min .  3 8 max .
```
```text
3 8
```

## Bits

### `AND` `OR` `XOR`
`AND ( a b -- a&b )` · `OR ( a b -- a|b )` · `XOR ( a b -- a^b )`
Bit by bit: a 1 where both have one, where either has, where only one
has. Also the logic of flags (group 3).

```forth
12 10 and .  12 10 or .  12 10 xor .
```
```text
8 14 6
```

### `INVERT`
`INVERT ( x -- ~x )`
Turns every bit over (true to false and back).

```forth
0 invert .
```
```text
-1
```

### `LSHIFT` `RSHIFT`
`LSHIFT ( x n -- x<<n )` · `RSHIFT ( x n -- x>>n )`
Moves the bits n places left or right, 0s coming in (RSHIFT doesn't
keep the sign).

```forth
1 4 lshift .  256 3 rshift .  hex -1 4 rshift u. decimal
```
```text
16 32 FFF
```

## Mixed sizes

These take or give a double number (two cells; group 4).

### `S>D`
`S>D ( n -- d )`
Makes a number a double, with its sign.

```forth
-5 s>d d.
```
```text
-5
```

### `M*`
`M* ( a b -- d )`
Multiplies, the answer a double: no overflow.

```forth
1000 1000 m* d.
```
```text
1000000
```

### `UM*`
`UM* ( u1 u2 -- ud )`
The same for unsigned numbers.

```forth
65535 2 um* d.
```
```text
131070
```

### `UM/MOD`
`UM/MOD ( ud u -- remainder quotient )`
Divides an unsigned double by a number.

```forth
100000. 7 um/mod . .
```
```text
14285 5
```

### `FM/MOD` `SM/REM`
`FM/MOD ( d n -- remainder quotient )` · `SM/REM ( d n -- remainder quotient )`
Divide a double by a number: FM/MOD rounds down (floored), SM/REM
towards zero (symmetric). They differ only for negative answers.

```forth
-7. 2 fm/mod . .  -7. 2 sm/rem . .
```
```text
-4 1 -3 -1
```

### `M*/`
`M*/ ( d n1 n2 -- d*n1/n2 )`
A double times n1 over n2, with a triple-sized product in between.

```forth
1000000. 3 4 m*/ d.
```
```text
750000
```
