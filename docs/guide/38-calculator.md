# 38. Project: a calculator

Logo already works out sums. This chapter makes it do so the hard way:
a calculator that reads a line such as `2+3*(4-1)`, works out what it
means, and gives the answer. Programming languages, Logo included, do
exactly this with every line you type, so it's a look at how Logo
itself works.

The job splits into three steps, each with its own procedures:

1. **Tokens:** cut the line into numbers and symbols.
2. **Tree:** work out which parts belong together. In `2+3*4` the
   `3*4` is done first.
3. **Value:** work out the answer from the tree.

## Step 1: tokens

READLIST gives a list of words, but people don't always type spaces:

```logo
show readlist
```
<!-- input: 2+3*(4 - 1) -->

```text
2+3*(4 - 1)
[2+3* ( 4 - 1 )]
```

`2+3*` is one word. `split` goes through a word letter by letter. It
collects digits and dots into a number, and makes every other
character a token of its own:

```logo
to split :w
localmake "out []
localmake "num "
foreach :w [
  ifelse memberp ? "0123456789. [make "num word :num ?] [
    if not emptyp :num [queue "out :num make "num "]
    queue "out ?
  ]
]
if not emptyp :num [queue "out :num]
output :out
end

to tokens :line
output map.se "split :line
end
```

```logo
show tokens [2+3*(4 - 1)]
show tokens [12.5/-3]
```

```text
[2 + 3 * ( 4 - 1 )]
[12.5 / - 3]
```

`memberp ? "0123456789.` asks whether the letter is one of the
characters in that word: a digit or a dot.

## Step 2: the tree

A tree here is a list like `[+ 2 [* 3 4]]`: the operation first, then
the two things it works on, each of which can be a tree itself. That
shape makes the order of working clear: the `[* 3 4]` inside has to be
done before the `+` can be.

### Looking at the tokens

The tokens are kept in a variable called `toks`. Two small procedures
look at them: `peek` tells you the next token without using it, and
`take` uses it up. Both say `end` when there's nothing left:

```logo
to peek
if emptyp :toks [output "end]
output first :toks
end

to take
localmake "t peek
if not emptyp :toks [make "toks butfirst :toks]
output :t
end
```

### Three levels

The rules of arithmetic say `*` and `/` go before `+` and `-`, and
brackets go before anything. The parser has one procedure for each
level:

- An **expression** is terms joined by `+` or `-`.
- A **term** is factors joined by `*` or `/`.
- A **factor** is a number, a minus sign and a factor, or an
  expression in brackets.

Each procedure is that sentence turned into Logo:

```logo
to expression
localmake "left term
while [memberp peek [+ -]] [make "left (list take :left term)]
output :left
end

to term
localmake "left factor
while [memberp peek [* /]] [make "left (list take :left factor)]
output :left
end

to factor
localmake "t take
if numberp :t [output :t]
if :t = "- [output list "- factor]
if :t = "|(| [
  localmake "inside expression
  if not equalp take "|)| [(throw "calc [a ( is missing its )])]
  output :inside
]
(throw "calc (sentence [I didn't expect] :t))
end
```

Some things to notice:

- **`(list take :left term)`** works out its inputs left to right: it
  takes the `+`, then uses the tree so far, then reads the next term.
  The new tree has the old one inside it, so `10-4-3` becomes
  `[- [- 10 4] 3]`, done left to right as it should be.
- **`expression` calls `term`, which calls `factor`, which can call
  `expression` again** for brackets. That's recursion between three
  procedures instead of one, and it's how brackets inside brackets
  work.
- **The brackets are written `"|(|` and `"|)|`.** A bare `"(` would end
  the word straight away, because Logo treats round brackets as
  separate even after a quote.
- **Mistakes are THROWn** with a message, as in chapter 26. The round
  brackets around THROW let it carry the message as a second input.

`tree` puts the tokens in place, reads one expression, and checks
nothing is left over:

```logo
to tree :line
make "toks tokens :line
localmake "result expression
if not emptyp :toks [(throw "calc (sentence [I didn't expect] first :toks))]
output :result
end
```

```logo
show tree [2+3*4]
show tree [(2+3)*4]
show tree [10 - 4 - 3]
show tree [-2*3]
```

```text
[+ 2 [* 3 4]]
[* [+ 2 3] 4]
[- [- 10 4] 3]
[* [- 2] 3]
```

The first two show the point of it all: the same numbers and
operations give different trees, depending on the brackets.

## Step 3: the value

Working out a tree is recursion again. A number is its own value. A
two-item tree is a minus sign and something to make negative.
Otherwise, work out both sides and combine them:

```logo
to value :t
if numberp :t [output :t]
if 2 = count :t [output minus value last :t]
localmake "a value item 2 :t
localmake "b value item 3 :t
case first :t [
  [[+] output :a + :b]
  [[-] output :a - :b]
  [[*] output :a * :b]
  [[/] output :a / :b]
]
end
```

```logo
show value tree [2+3*4]
show value tree [10 - 4 - 3]
show value tree [(1.5 + 2.5) / -2]
```

```text
14
3
-2
```

## Mistakes

CATCH collects the messages the parser throws, so they can be shown
instead of stopping the program:

```logo
show catch "calc [value tree [2 + * 3]]
show catch "calc [value tree [(2 + 3]]
show catch "calc [value tree [2 3]]
show catch "calc [value tree [2 + x]]
```

```text
[I didn't expect *]
[a ( is missing its )]
[I didn't expect 3]
[I didn't expect x]
```

## The calculator

The last procedure puts it all in a loop:

```logo
to calculator
print [Type a sum, or quit.]
forever [
  localmake "line readlist
  if equalp :line [quit] [stop]
  if not emptyp :line [print catch "calc [value tree :line]]
]
end
```

```logo
calculator
```
<!-- input: 1+2*3 -->
<!-- input: (1+2)*3 -->
<!-- input: 2 + (3 -->
<!-- input: 7/2 -->
<!-- input: quit -->

```text
Type a sum, or quit.
1+2*3
7
(1+2)*3
9
2 + (3
a ( is missing its )
7/2
3.5
quit
```

## What you've built

| Step | Procedures | Idea |
|---|---|---|
| tokens | `split`, `tokens` | going through a word letter by letter |
| tree | `expression`, `term`, `factor`, `tree` | rules turned into procedures that call each other |
| value | `value` | recursion over a tree |
| calculator | `calculator` | a loop, with CATCH for mistakes |

This is the plan of nearly every interpreter, Logo's included, just
with more rules.

## Things to try

- Add `^` for powers, done before `*` and `/`. (Add a level between
  `term` and `factor`, and use `power` in `value`.)
- Keep the last answer in a variable, and let the user type `ans` to
  use it: `ans * 2`.
- Make `value` check for dividing by zero and throw a friendly message.
- Add `sqrt` as a factor: the word `sqrt` followed by a factor.
