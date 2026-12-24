# 21. Reading error messages

Everybody's programs go wrong, including the programs of people who've
written them for fifty years. The difference between a beginner and an
expert isn't that the expert makes fewer mistakes. It's that the expert
finds them faster.

This part of the guide is about finding them. It starts with the first
clue you get: the message Logo prints when it can't go on.

## Logo tells you what it was doing

An error message is Logo's best guess at what went wrong. It always
names the thing that couldn't work, and it usually says why. Here are
the ones you'll meet most often, with what they mean.

### I don't know how to ...

```logo error
prnit [hello]
```

```text
I don't know how to prnit
```

Logo found a word it doesn't know as a procedure. Most of the time it's
a typing mistake: `prnit` for `print`, or `fd50` with no space, which
Logo reads as one word. Sometimes it's a procedure you meant to define
but haven't yet, or one you defined in a different session and didn't
load.

```logo error
fd50
```

```text
I don't know how to fd50
```

### not enough inputs to ...

```logo error
print
```

```text
not enough inputs to print
```

`print` needs something to print, and the line ended before it got
one. The same happens with `fd` on its own, `rt` at the end of a line,
or `3 +` with nothing after the plus.

```logo error
print 3 +
```

```text
not enough inputs to +
```

### ... doesn't like ... as input

```logo error
fd "ten
```

```text
fd doesn't like ten as input
```

The procedure got an input, but not one it can use. `fd` needs a
number, and `ten` is a word. This message names both the procedure and
the input, which usually makes it the easiest message to fix. Some more:

```logo error
print 10 / 0
```

```text
/ doesn't like 0 as input
```

```logo error
print first []
```

```text
first doesn't like [] as input
```

```logo error
print item 5 [a b c]
```

```text
item doesn't like 5 as input
```

You can't divide by zero, an empty list has no first item, and a list
of three things has no fifth one. When you see this message for an
input you didn't type yourself, the question to ask is: *how did that
value get there?* Chapter 24 shows how to find out.

### ... has no value

```logo error
print :size
```

```text
size has no value
```

You asked for the value in the box called `size`, and there's no such
box. Either you never made it, or it belongs to a procedure that has
finished (its inputs and LOCAL boxes disappear when it ends), or you
spelled the name differently in two places.

### You don't say what to do with ...

```logo error
3 + 4
```

```text
You don't say what to do with 7
```

Logo worked out an answer and nothing used it. You probably meant
`print 3 + 4`. You'll also see this one when a procedure takes fewer
inputs than you gave it:

```logo error
print sum 1 2 3
```

```text
3
You don't say what to do with 3
```

`sum` takes two inputs, so `print sum 1 2` printed 3, and the last 3
was left over. Round brackets let `sum` take more: `print (sum 1 2 3)`
prints 6.

### ... didn't output to ...

```logo error
repeat 4 fd 10
```

```text
fd didn't output to repeat
```

`repeat` wanted a list of instructions as its second input. Without
the square brackets, Logo ran `fd 10` to get that input, and `fd` gives
nothing back. The fix is the brackets: `repeat 4 [fd 10]`.

## Where it happened

When the mistake is inside a procedure, the message says which one, and
shows the line that went wrong:

```logo
to square :size
repeat 4 [fd :sise rt 90]
end
```

```logo error
square 50
```

```text
sise has no value  in square
[repeat 4 [fd :sise rt 90]]
```

That's two clues: the procedure (`square`) and the line inside it.
Here the line shows the spelling mistake straight away.

When one procedure uses another, the message names the one where the
error actually happened, which isn't always the one you typed:

```logo
to square :size
repeat 4 [fd :size rt 90]
end

to house :size
square :size
triangel :size
end
```

```logo error
house 40
```

```text
I don't know how to triangel  in house
[triangel :size]
```

The square was drawn, so the first line of `house` worked. The second
line has the mistake.

## When the message scrolls away

While you're drawing, only a few lines of text show under the picture,
and a long message can scroll off before you've read it. `lasterror`
prints the last error message again, with its line. If you'd like more
room while you test, `setsplit 12` gives the text 12 rows (chapter 2).

## Reading a message well

When you see an error message:

1. **Read the whole message.** It's short, and every word in it is a
   clue.
2. **Find the procedure and the line** it names. Look at that line
   first.
3. **Ask what Logo saw**, not what you meant. Logo saw `fd50` as one
   word, `"ten` as a word and not a number, and `sise` as a box nobody
   made.
4. **If the bad value came from somewhere else**, follow it back:
   where was it made, and what was it then?

## Things to try

1. Make each of the messages in this chapter happen on purpose, with
   your own mistakes. Can you make `setpc` complain? `item`? `word`?
2. Type `rt` on its own, then `print word "a`. Which message do you
   get, and why?
3. Write a procedure with two mistakes in it, on different lines. Which
   one does Logo report? Fix it and run it again.
