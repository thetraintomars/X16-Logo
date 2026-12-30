# 3. Comparing and logic

A *flag* is a number standing for yes or no: 0 is false, and true is
-1 (every bit set), so AND, OR and INVERT work on flags too. IF takes
any number that isn't 0 as true.

## Flags

### `TRUE` `FALSE`
`TRUE ( -- -1 )` · `FALSE ( -- 0 )`
The two flags.

```forth
true . false .
```
```text
-1 0
```

## Comparing two numbers

### `=` `<>`
`= ( a b -- flag )` · `<> ( a b -- flag )`
Equal, not equal.

```forth
3 3 = .  3 4 <> .
```
```text
-1 -1
```

### `<` `>`
`< ( a b -- flag )` · `> ( a b -- flag )`
Less than, more than, as signed numbers.

```forth
2 5 < .  -1 0 > .
```
```text
-1 0
```

### `U<` `U>`
`U< ( u1 u2 -- flag )` · `U> ( u1 u2 -- flag )`
The same as unsigned numbers (0 to 65535): -1 is 65535 there.

```forth
-1 0 u> .  -1 0 > .
```
```text
-1 0
```

### `WITHIN`
`WITHIN ( n low high -- flag )`
True if n is low or more, and less than high (high is left out).

```forth
5 1 10 within .  10 1 10 within .
```
```text
-1 0
```

## Comparing with 0

### `0=` `0<>`
`0= ( n -- flag )` · `0<> ( n -- flag )`
Is it 0, is it not. `0=` also turns a flag round.

```forth
0 0= .  7 0<> .  true 0= .
```
```text
-1 -1 0
```

### `0<` `0>`
`0< ( n -- flag )` · `0> ( n -- flag )`
Negative, positive.

```forth
-3 0< .  -3 0> .
```
```text
-1 0
```

## Logic

`AND`, `OR`, `XOR` and `INVERT` (group 2) combine flags: both, either,
only one, not.

```forth
3 0> 4 0> and .  3 0< 4 0> or .  true invert .
```
```text
-1 -1 0
```
