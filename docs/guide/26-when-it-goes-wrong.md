# 26. When things go wrong

So far, an error has always meant the same thing: Logo prints a
message, stops the program, and goes back to the `?` prompt. This
chapter shows two ways to change that:

- **for you, while you're finding a mistake:** stop *inside* the
  procedure where the error happened, so you can look around;
- **for your program:** notice that something went wrong and deal with
  it, without stopping at all.

## Pausing on an error: ERRACT

`erract` is a box that Logo looks in whenever an error happens. If it
holds a list of instructions, Logo runs them. Put `[pause]` in it, and
every error becomes a PAUSE, right where it happened:

```logo
to oops :x
print 10 / :x
print [All done.]
end
```

```logo
make "erract [pause]
oops 0
```
<!-- input: show :x -->
<!-- input: co -->

```text
/ doesn't like 0 as input  in oops
[print 10 / :x]
Pausing...
oops? show :x
0
oops? co
```

Logo printed the message as usual, then paused inside `oops`, with its
input still there to look at. That's often all you need to see why it
went wrong: here, `:x` is 0. When you type `co`, the procedure doesn't
carry on (the line that failed can't be finished), so you go back to
the `?` prompt.

This is most useful in a long program, where the error happens deep
inside procedures you didn't call yourself, and the values that caused
it are gone by the time you're back at the `?` prompt.

To go back to the usual way, erase the box:

```logo norun
ern "erract
```

## Catching an error: CATCH

Sometimes an error isn't a mistake in your program at all: a player
types a word where you asked for a number, or a file you wanted to
load isn't there. A finished program should deal with those, instead
of stopping.

`catch "error [...]` runs a list of instructions. If one of them causes
an error, the error is *caught*: Logo stops running the list, but
doesn't print a message or stop the program. It carries on after the
CATCH:

```logo
to safe.divide :a :b
catch "error [output :a / :b]
print [Can't divide by zero, so I'll use 0.]
output 0
end
```

```logo
print safe.divide 10 2
print safe.divide 10 0
```

```text
5
Can't divide by zero, so I'll use 0.
0
```

When there's no error, `output` inside the list ends `safe.divide` as
usual. When there is one, Logo leaves the list and goes on to the next
line.

## What went wrong: ERROR

After a caught error, `error` outputs a list that describes it: a
number for the kind of error, the message, the procedure it happened
in, and the line:

```logo
to divide.ten :n
print 10 / :n
end
```

```logo
catch "error [divide.ten 0]
show error
```

```text
[4 / doesn't like 0 as input divide.ten [print 10 / :n]]
```

`error` gives this list only once: after that, it outputs `[]` until
another error is caught. So save it in a box if you need it twice:
`make "problem error`.

## Asking until the answer makes sense

Here's a practical use: asking for a number until you get one. `numberp`
(chapter 15) checks the answer, and the procedure asks again if it
isn't a number:

```logo
to ask.number :question
print :question
localmake "answer readword
if numberp :answer [output :answer]
print [That's not a number. Try again.]
output ask.number :question
end
```

```logo
make "age ask.number [How old are you?]
```
<!-- input: twelve -->
<!-- input: 12 -->

```text
How old are you?
twelve
That's not a number. Try again.
How old are you?
12
```

```logo
print se [Next year you'll be] :age + 1
```

```text
Next year you'll be 13
```

No error happens at all here, because the procedure checks first.
Checking first is usually clearer than catching an error afterwards.
CATCH is for the cases you can't check in advance, such as a file that
can't be read.

## Your own errors: THROW

Your own procedures can give errors too. `(throw "error [message])`
stops the program with your message, just like a built-in error:

```logo
to set.age :n
if :n < 0 [(throw "error [An age can't be negative.])]
make "age :n
end
```

```logo error
set.age -3
```

```text
An age can't be negative.
```

The round brackets are needed because `throw` has two inputs here.
A good error message says what was wrong, in words the person using
the program will understand.

## Other tags: a quick way out

The word after `catch` and `throw` is a *tag*. `"error` is a special
one, but you can make up your own. `throw "found` jumps straight out to
the `catch "found` around it, however deeply nested the procedures in
between are. If THROW has a second input, CATCH outputs it:

```logo
to first.big :nums
foreach :nums [if ? > 100 [(throw "found ?)]]
output "none
end
```

```logo
print catch "found [first.big [5 300 40 900]]
print catch "found [first.big [5 30]]
```

```text
300
none
```

As soon as `foreach` finds a number over 100, THROW leaves both the
`foreach` and `first.big`, and CATCH outputs the number. If nothing is
thrown, CATCH outputs what the list outputs: `first.big` gives `none`.

Use this sparingly. A program full of jumps is hard to follow. It's
best for "stop everything, we've found it" or "give up, this can't be
done".

## Things to try

1. Change `safe.divide` so it prints the error message it caught,
   using `error`.
2. Write `ask.yes.no` that asks a question and keeps asking until the
   answer is `yes` or `no`, then outputs `true` or `false`.
3. Write a procedure that loads a file whose name you give it, and
   prints "No such file" instead of stopping with an error if the file
   isn't there. (Use `catch "error [load :name]`.)
4. Set `erract` to `[pause]`, then make each of chapter 21's errors
   happen inside a procedure of your own. Look at the inputs each time.
