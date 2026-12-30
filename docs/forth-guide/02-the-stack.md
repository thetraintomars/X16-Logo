# The stack

Every Forth word takes what it needs from the top of the stack and
leaves its answer there. That is the whole plan of the language: no
names for the numbers in between, just the pile. This chapter is about
the words that rearrange the pile, so the right numbers are on top when
you need them.

## Stack pictures

Forth programmers describe a word with a *stack picture*: what is on
the stack before, two dashes, what is there after, the top on the
right. `+` is

    + ( a b -- sum )

It takes two numbers, a and b (b on top), and leaves one, their sum.
`.` is `( n -- )`: it takes one and leaves nothing. You'll see these
pictures all through this guide, and soon write your own.

## DUP and DROP

`DUP` ( n -- n n ) makes a copy of the top number. With it, a number
can be used twice, for example multiplied by itself:

```forth
7 dup * .
```

```text
49
```

`DROP` ( n -- ) throws the top number away:

```forth
1 2 drop .s
```

```text
<1> 1
```

```forth
drop
```

## SWAP and OVER

`SWAP` ( a b -- b a ) changes the order of the top two:

```forth
1 2 swap .s
```

```text
<2> 2 1
```

That matters for `-` and `/`, where order counts. `10 3 -` is 7; if
the 3 came first, `SWAP` puts things right:

```forth
2drop
3 10 swap - .
```

```text
7
```

(`2DROP` drops two at once; there is a `2DUP` as well, which copies the
top two.)

`OVER` ( a b -- a b a ) copies the second number to the top, keeping
both:

```forth
5 8 over .s
```

```text
<3> 5 8 5
```

```forth
2drop drop
```

## ROT

`ROT` ( a b c -- b c a ) takes the third number out and puts it on
top: the three rotate.

```forth
1 2 3 rot .s
```

```text
<3> 2 3 1
```

```forth
2drop drop
```

Two more come up often enough to know: `NIP` ( a b -- b ) drops the
second number, and `TUCK` ( a b -- b a b ) puts a copy of the top under
the second.

```forth
1 2 nip .s
```

```text
<1> 2
```

```forth
drop
3 4 tuck .s
```

```text
<3> 4 3 4
```

```forth
2drop drop
```

## Working things out

The square of 12, then the square of 12 plus the square of 5:

```forth
12 dup * .
12 dup * 5 dup * + .
```

```text
144
169
```

The average of 18 and 25, whole numbers only: add them, divide by 2.

```forth
18 25 + 2 / .
```

```text
21
```

The area and the edge of a rectangle 6 by 4 in one go. `2DUP` keeps
both sides for the second sum:

```forth
6 4 2dup * . + 2 * .
```

```text
24 20
```

The `24` is the area (6 × 4) and the `20` is the edge, (6 + 4) × 2.
Read it slowly with the stack in mind: after `2DUP` it holds `6 4 6
4`; `*` makes `6 4 24`; `.` prints 24 and leaves `6 4`; `+` makes 10,
`2 *` makes 20.

## Why a stack?

It seems a strange way to work at first, but it has two big
advantages. There are no names to invent for the numbers between the
steps, so words stay short. And it is very quick for the computer: the
stack is a few bytes of fast memory that the X16's processor reaches
in one step. Most of what makes Forth fast starts here.

The one rule to remember: a word should leave the stack as its picture
says. If you are not sure, `.S` will tell you.

## Things to try

1. Use `DUP` and `*` to work out 25 squared, then 2 to the power 8
   (`2 dup * dup * dup *`). Why does that give 256?
2. Put `3 7` on the stack. Using `SWAP` and `-`, print 4.
3. What does `1 2 3 rot rot .s` show? Can you predict it first?
4. `9 dup 1 + * .` works out 9 × (9 + 1). Write the same with `OVER`
   instead of `DUP`, starting `9 1`.
