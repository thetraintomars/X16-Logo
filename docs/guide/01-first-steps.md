# 1. First steps

## Starting Logo

Copy `LOGO.PRG`, `LOGO.BNK` and the `LOGOLIB` folder to the X16's SD
card, and the `examples` folder too if you'd like the example
programs. Then, at the X16's BASIC prompt, type:

```text
LOAD "LOGO.PRG"
RUN
```

After a moment Logo greets you and shows a question mark:

```text
?
```

That's the **prompt**. It means Logo is waiting for you to tell it
something.

## Your first instruction

Type this and press Return:

```logo
print [Hello!]
```

Logo prints `Hello!`. `print` is a **command**: a word Logo knows how
to carry out. The square brackets hold a **list**, the thing you want
printed. Try a longer one:

```logo
print [I am learning Logo]
```

## Logo as a calculator

Logo knows arithmetic. Try:

```logo
print 3 + 4
print 12 * 5
print 100 / 8
print 2 + 3 * 4
```

`*` means multiply and `/` means divide. The last one prints 14, not
20: just as in maths class, Logo multiplies before it adds. Brackets
change the order:

```logo
print (2 + 3) * 4
```

Here are a few more things Logo can work out:

```logo
print sqrt 81
print random 10
print random 10
```

`sqrt` gives the square root. `random 10` picks a number from 0 to 9,
so you'll probably get two different answers.

`show` is like `print`, but it shows lists with their brackets, so you
can see exactly what something is:

```logo
show [Hello!]
```

## Mistakes

Everybody types things wrong. Logo will tell you what it didn't
understand, and nothing bad happens. Try typing this on purpose:

```logo norun
prnit [Hello]
```

Logo answers:

```text
I don't know how to prnit
```

It has never heard of a command called `prnit`. Here's another:

```logo norun
print
```

```text
not enough inputs to print
```

`print` needs something to print, and you didn't give it anything.

When a message appears, read it, then type the line again correctly.
You don't need to retype everything: press the **up arrow** key and
Logo brings back the last line you typed. Use the left and right arrows
to move along it, fix the mistake, and press Return. The up arrow goes
back through your last 20 lines.

## Getting help

If you forget how a command goes, ask Logo. `help "print` shows how to
type `print`, what it does, and a short example:

```logo norun
help "print
```

`help` on its own lists the groups of commands, and `help` with a
group's number, such as `help 10` for the turtle, lists the commands
in that group. The same help is in the
[language reference](../reference/README.md).

## Stopping

If Logo is busy and you want it to stop, press **Ctrl+C** (hold Ctrl
and press C). It's the STOP key: whatever Logo was doing ends, and you
get the prompt back. You'll need it later, when you write instructions
that run for ever.

## Things to try

- Print your name.
- How many seconds are there in a day? Use Logo to multiply it out.
- `print random 6` gives 0 to 5. How could you make it give 1 to 6,
  like a dice? (Hint: you can add to it.)
- What does `print 7 / 2` give? And `print remainder 7 2`?
