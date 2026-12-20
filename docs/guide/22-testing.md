# 22. Testing: knowing it works

How do you know a procedure works? Most people try it once, see a
sensible answer, and move on. That finds some mistakes. It misses the
ones that only happen with an unusual input: an empty list, a negative
number, two things the same.

This chapter shows a habit that catches those mistakes early:
**decide what the right answers are before you write the procedure**,
then let Logo check them for you.

## A procedure that checks

Here's a small tool. It takes an instruction in a list, and the answer
that instruction should give. It runs the instruction and says whether
the answer was right:

```logo
to check :expr :want
localmake "got run :expr
ifelse equalp :got :want [print se [ok:] :expr] [(print [WRONG:] :expr [gave] :got [instead of] :want)]
end
```

`run` (chapter 14) runs the list and hands back its answer, and
`equalp` compares two things, words, numbers or lists. Try it on some
primitives you already know:

```logo
check [sum 2 3] 5
check [first [cat dog]] "cat
check [butfirst [cat dog bird]] [dog bird]
check [count "banana] 5
```

```text
ok: sum 2 3
ok: first [cat dog]
ok: butfirst [cat dog bird]
WRONG: count "banana gave 6 instead of 5
```

The last one is a mistake in the *test*, not in Logo: "banana" has six
letters. That happens too, and it's one reason to keep tests simple
enough to check by eye.

## Answers first

Suppose you need an operation `bigger` that outputs the bigger of two
numbers. Before writing it, write down what it should do, as checks:

```logo norun
check [bigger 3 8] 8
check [bigger 8 3] 8
check [bigger 5 5] 5
```

Thinking up these examples is most of the work of designing the
procedure. The third one asks a question you might not have thought
about otherwise: what if they're the same? (Either answer is fine
here, because they're the same number.)

Now write it:

```logo
to bigger :a :b
if :a > :b [output :a]
output :b
end
```

and run the checks:

```logo
check [bigger 3 8] 8
check [bigger 8 3] 8
check [bigger 5 5] 5
```

```text
ok: bigger 3 8
ok: bigger 8 3
ok: bigger 5 5
```

## The unusual cases

Now a bigger job: `largest` should output the largest number in a
list. The examples, before any code:

- `largest [3 9 4]` is 9: the largest is in the middle.
- `largest [7]` is 7: a list of one.
- `largest [-5 -2 -9]` is -2: all negative.

The last two are the unusual cases. They're easy to skip, so it helps
to ask, every time: *what's the smallest input? What about zero, or
negative numbers? What about two the same?*

Here's a first try, using recursion from chapter 16:

```logo
to largest :nums
if emptyp :nums [output 0]
output bigger first :nums largest butfirst :nums
end
```

```logo
check [largest [3 9 4]] 9
check [largest [7]] 7
check [largest [-5 -2 -9]] -2
```

```text
ok: largest [3 9 4]
ok: largest [7]
WRONG: largest [-5 -2 -9] gave 0 instead of -2
```

Trying it once with `[3 9 4]` would have looked fine. The check finds
the mistake: an empty list gives 0, and 0 is bigger than every negative
number, so 0 wins. The fix is to stop one step earlier, at a list of
one number, whose largest is that number:

```logo
to largest :nums
if emptyp butfirst :nums [output first :nums]
output bigger first :nums largest butfirst :nums
end
```

```logo
check [largest [3 9 4]] 9
check [largest [7]] 7
check [largest [-5 -2 -9]] -2
```

```text
ok: largest [3 9 4]
ok: largest [7]
ok: largest [-5 -2 -9]
```

(What should `largest []` give? There's no good answer, so this version
gives an error: `butfirst doesn't like [] as input`. That's fair. Your
checks can say what a procedure *isn't* meant to handle as well.)

## Keep the checks

The checks are worth keeping. Put them in a procedure of their own:

```logo
to test.largest
check [largest [3 9 4]] 9
check [largest [7]] 7
check [largest [-5 -2 -9]] -2
check [largest [4 4 1]] 4
end
```

```logo
test.largest
```

```text
ok: largest [3 9 4]
ok: largest [7]
ok: largest [-5 -2 -9]
ok: largest [4 4 1]
```

Now, whenever you change `largest`, typing `test.largest` tells you at
once whether it still works. When you `save` your work (chapter 4), the
test procedures are saved with it, and they load back with everything
else.

A program with several procedures can have one test procedure for
each, and a `test.all` that runs them all:

```logo
to test.all
test.largest
check [bigger 2 1] 2
end
```

Get into the habit of typing `test.all` after every change. When a
change breaks something you'd forgotten about, you find out straight
away, while you still remember what you changed.

## A recipe

When you write a new procedure:

1. **Say what it takes and what it gives.** "`largest` takes a list of
   numbers and outputs the largest one."
2. **Write examples as checks,** including the unusual cases.
3. **Write the procedure.**
4. **Run the checks.** If one fails, decide whether the procedure or
   the check is wrong.
5. **Keep the checks** in a test procedure.

This recipe comes from a book called *How to Design Programs*, where it
is used for every program in the book.

## Things to try

1. Write checks for `smallest`, then write it.
2. Write checks for an operation `average` that outputs the average of
   a list of numbers. What should it do with an empty list?
3. Chapter 16's `reversed` (or your own version of it): write five
   checks, including a word of one letter and a palindrome.
4. Change `check` so it also counts how many checks failed. (Hint: a
   box that `test.all` sets to 0 first, and that `check` adds 1 to.)
