# 1. The stack

Words that move numbers about on the stack. In a stack picture
`( before -- after )` the top of the stack is on the right.

## One number at a time

### `DUP`
`DUP ( x -- x x )`
Copies the top number.

```forth
5 dup .s
```
```text
<2> 5 5
```

### `DROP`
`DROP ( x -- )`
Throws away the top number.

```forth
1 2 drop .s
```
```text
<1> 1
```

### `SWAP`
`SWAP ( a b -- b a )`
Swaps the top two numbers.

```forth
1 2 swap .s
```
```text
<2> 2 1
```

### `OVER`
`OVER ( a b -- a b a )`
Copies the second number to the top.

```forth
1 2 over .s
```
```text
<3> 1 2 1
```

### `ROT`
`ROT ( a b c -- b c a )`
Brings the third number to the top.

```forth
1 2 3 rot .s
```
```text
<3> 2 3 1
```

### `NIP`
`NIP ( a b -- b )`
Throws away the second number.

```forth
1 2 nip .s
```
```text
<1> 2
```

### `TUCK`
`TUCK ( a b -- b a b )`
Copies the top number under the second.

```forth
1 2 tuck .s
```
```text
<3> 2 1 2
```

### `?DUP`
`?DUP ( x -- x x | 0 )`
Copies the top number unless it is 0. Handy before IF.

```forth
3 ?dup .s
```
```text
<2> 3 3
```

```forth
0 ?dup .s
```
```text
<1> 0
```

### `PICK`
`PICK ( xn ... x0 n -- xn ... x0 xn )`
Copies the number n down (0 PICK is DUP, 1 PICK is OVER).

```forth
10 20 30 2 pick .s
```
```text
<4> 10 20 30 10
```

### `ROLL`
`ROLL ( xn ... x0 n -- xn-1 ... x0 xn )`
Moves the number n down to the top (2 ROLL is ROT).

```forth
10 20 30 40 3 roll .s
```
```text
<4> 20 30 40 10
```

## Two at a time

### `2DUP`
`2DUP ( a b -- a b a b )`
Copies the top two numbers (or a double number, or an address and
length).

```forth
1 2 2dup .s
```
```text
<4> 1 2 1 2
```

### `2DROP`
`2DROP ( a b -- )`
Throws away the top two.

```forth
1 2 3 2drop .s
```
```text
<1> 1
```

### `2SWAP`
`2SWAP ( a b c d -- c d a b )`
Swaps the top two pairs.

```forth
1 2 3 4 2swap .s
```
```text
<4> 3 4 1 2
```

### `2OVER`
`2OVER ( a b c d -- a b c d a b )`
Copies the second pair to the top.

```forth
1 2 3 4 2over .s
```
```text
<6> 1 2 3 4 1 2
```

### `2ROT`
`2ROT ( a b c d e f -- c d e f a b )`
Brings the third pair to the top.

```forth
1 2 3 4 5 6 2rot .s
```
```text
<6> 3 4 5 6 1 2
```

## Looking at the stack

### `.S`
`.S ( -- )`
Shows how many numbers are on the stack, in angle brackets, then the
numbers, the top last. Changes nothing.

```forth
1 2 3 .s
```
```text
<3> 1 2 3
```

### `DEPTH`
`DEPTH ( -- n )`
How many numbers were on the stack.

```forth
7 8 depth .
```
```text
2
```

## The return stack

Forth keeps a second stack for the places words go back to. A word can
keep numbers there for a while, but must take them all back before it
ends, and a DO loop's counters are kept there too (inside a loop, `R@`
isn't what was put there before it).

### `>R` `R>` `R@`
`>R ( x -- )` · `R> ( -- x )` · `R@ ( -- x )`
`>R` moves a number to the return stack, `R>` moves it back, `R@`
copies it. Only inside a definition.

```forth
: under3 ( a b -- a+3 b )  >r 3 + r> ;
1 2 under3 .s
```
```text
<2> 4 2
```

### `2>R` `2R>` `2R@`
`2>R ( a b -- )` · `2R> ( -- a b )` · `2R@ ( -- a b )`
The same for a pair (a double number, or an address and length).

```forth
: pair-twice ( a b -- a b a b )  2>r 2r@ 2r> ;
1 2 pair-twice .s
```
```text
<4> 1 2 1 2
```

### `N>R` `NR>`
`N>R ( x1 ... xn n -- )` · `NR> ( -- x1 ... xn n )`
Moves n numbers and their count to the return stack, and back.

```forth
: hide3 ( a b c -- a b c )  3 n>r nr> drop ;
1 2 3 hide3 .s
```
```text
<3> 1 2 3
```
