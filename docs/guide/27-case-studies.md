# 27. Three bugs, found and fixed

This chapter puts the tools of part 3 to work on three broken programs:
a drawing, a quiz and a game. Each one runs without an error message,
and each one is wrong. Try to find each mistake yourself before reading
how it was found.

## 1. The tree that falls over

This is chapter 10's tree, typed in again from memory:

```logo
to tree :size
if :size < 5 [stop]
fd :size
lt 30 tree :size * 0.7
rt 60 tree :size * 0.7
bk :size
end
```

```logo
cs
pu bk 80 pd
tree 60
```
<!-- picture: tree-broken -->

![A tangle of lines wandering off the edges of the screen, nothing like a tree](img/tree-broken.png)

That isn't a tree. It's a tangle that wanders off the edges of the
screen.

**First clue: the picture.** Every branch is drawn by `tree`, so every
branch is a smaller copy of the whole. When a recursive drawing goes
wrong everywhere, the mistake is usually in how each copy *ends*: it
doesn't leave the turtle where the next part expects it.

**Test the smallest case.** Chapter 23's rule is that a shape should
end where it started, facing the same way. Try the smallest trees,
starting from the middle facing up:

```logo
cs
tree 4
show pos
show heading
```

```text
[0 0]
0
```

A tree of size 4 draws nothing (it's below the stop rule), and ends
where it started. Good. Now the next size up, one that draws a trunk
but no branches:

```logo
cs
tree 6
show heading
```

```text
30
```

There it is: after a tree of size 6, the turtle faces 30 degrees right
instead of straight up. Follow the turns in `tree`: `lt 30`, then
`rt 60`, which is 30 to the right altogether. The last line goes back
down the trunk, but nothing turns back the 30 degrees. Chapter 10's
version has `lt 30 bk :size` on its last line. This one lost the
`lt 30`:

```logo
to tree :size
if :size < 5 [stop]
fd :size
lt 30 tree :size * 0.7
rt 60 tree :size * 0.7
lt 30 bk :size
end
```

```logo
cs
pu bk 80 pd
tree 60
```
<!-- picture: tree-fixed -->

![A neat, balanced tree](img/tree-fixed.png)

**What worked:** testing the smallest cases, one size at a time,
instead of staring at the full picture.

## 2. The quiz that marks everything wrong

```logo
to question :q :right
print :q
localmake "answer readlist
ifelse :answer = :right [print [Right!] output 1] [print [Sorry.] output 0]
end
```

```logo
print question [What is 7 times 8?] 56
```
<!-- input: 56 -->

```text
What is 7 times 8?
56
Sorry.
0
```

56 is right, but the quiz says it's wrong.

**Look at the values.** The comparison is `:answer = :right`. `:right`
is 56; what's in `:answer`? Put a line in to find out. First try
`print`:

```logo
to question :q :right
print :q
localmake "answer readlist
print :answer
ifelse :answer = :right [print [Right!] output 1] [print [Sorry.] output 0]
end
```

```logo
print question [What is 7 times 8?] 56
```
<!-- input: 56 -->

```text
What is 7 times 8?
56
56
Sorry.
0
```

It prints 56, so it looks the same. But PRINT leaves out the outside
brackets of a list. `show` keeps them. Change `print :answer` to
`show :answer`:

```logo
to question :q :right
print :q
localmake "answer readlist
show :answer
ifelse :answer = :right [print [Right!] output 1] [print [Sorry.] output 0]
end
```

```logo
print question [What is 7 times 8?] 56
```
<!-- input: 56 -->

```text
What is 7 times 8?
56
[56]
Sorry.
0
```

`readlist` always outputs a *list* of the words typed, even when
there's only one. The list `[56]` isn't the number 56. The fix is to
use `readword`, which outputs the line as one word (or `first readlist`
for the first word typed):

```logo
to question :q :right
print :q
localmake "answer readword
ifelse :answer = :right [print [Right!] output 1] [print [Sorry.] output 0]
end
```

```logo
print question [What is 7 times 8?] 56
```
<!-- input: 56 -->

```text
What is 7 times 8?
56
Right!
1
```

**What worked:** printing the values being compared, and using `show`
so that a list looks like a list. When two things look the same but
`=` says they're different, `show` both of them.

## 3. The game that never ends

In this game you have three lives. Each round there's a one-in-three
chance of being hit, and the game ends when the lives run out:

```logo
to dodge
make "lives 3
make "rounds 0
while [:lives > 0] [make "rounds :rounds + 1 if 0 = random 3 [make "live :lives - 1]]
(print [Game over after] :rounds [rounds])
end
```

```logo norun
dodge
```

Nothing happens. The game never says "Game over". Press **Ctrl+C** to
stop it.

**Stop it in the middle and look.** The game should end within a few
rounds, so something is wrong by round 11. Put a PAUSE there:

```logo
to dodge
make "lives 3
make "rounds 0
while [:lives > 0] [make "rounds :rounds + 1 if :rounds = 11 [pause] if 0 = random 3 [make "live :lives - 1]]
(print [Game over after] :rounds [rounds])
end
```

```logo
dodge
```
<!-- input: show :rounds -->
<!-- input: show :lives -->
<!-- input: throw "toplevel -->

```text
Pausing...
dodge? show :rounds
11
dodge? show :lives
3
dodge? throw "toplevel
```

After 11 rounds, you'd expect at least one hit, but `:lives` is still
3. (`throw "toplevel` at a pause prompt stops the program and goes back
to `?`, instead of continuing.)

**Find what should change it.** The only line that changes the lives
is `make "live :lives - 1`, and there's the typing mistake: `"live`
instead of `"lives`. Every hit puts 2 in a new box called `live`, and
`lives` stays at 3 for ever.

(`trace [[] [lives]]` would also have found it: TRACE would show the
first `make "lives 3` and then nothing more, which says the box never
changes.)

```logo
to dodge
make "lives 3
make "rounds 0
while [:lives > 0] [make "rounds :rounds + 1 if 0 = random 3 [make "lives :lives - 1]]
(print [Game over after] :rounds [rounds])
end
```

Now it ends. How many rounds it lasts depends on the random numbers.

**What worked:** pausing where something *should* have happened by
then, and looking at the values that control the loop.

## What the three have in common

None of these mistakes gave an error message. In each one:

1. Something was wrong, and it was possible to say exactly what (the
   turtle faces 30, the answer is a list, the lives never change).
2. That came from **looking at real values**: the heading, the answer,
   the box.
3. The mistake was then easy to see in one line of the program.

The tools matter less than the habit: when a program surprises you,
don't guess. Look at the values.

## Things to try

1. Break chapter 10's snowflake by changing one angle, then find the
   mistake using the smallest cases.
2. Chapter 18's guessing game, with `readlist` in place of `readword`:
   does it still work? Why or why not?
3. Write a game loop like `dodge` with a different mistake, such as
   `while [:lives < 0]`, and give it to someone to find.
