# 28. Is it fast enough?

The X16 runs at 8 MHz, thousands of times slower than a modern
computer. Most programs in this guide are still quick enough. But a
game that has to move things smoothly, or a program that works through
a long list, can be too slow, and then it matters which way you do
things.

This chapter shows how to measure, so you know which way is faster
instead of guessing.

## TIMEIT

`timeit` runs a list of instructions and says how long it took. With
round brackets and a number, it runs the list that many times and also
says how long each one took:

```logo norun
(timeit [make "y 1] 3000)
```

```text
1.25 seconds, 0.42 ms each
```

That's the time for 3000 MAKEs, and for one. The X16's clock counts in
sixtieths of a second, so a measurement that takes less than about a
second isn't very exact. Choose a count that makes it take a second or
two.

(The times in this chapter were measured with the X16 emulator running
at the real X16's speed. Yours may be a little different, but which way
is faster stays the same.)

## Comparing two ways

TIMEIT is most useful for comparing two ways of doing the same thing.
Give both the same count, and compare the times.

### Squaring a number

```logo norun
make "x 7
(timeit [ignore :x * :x] 2000)
(timeit [ignore power :x 2] 2000)
```

```text
1.23 seconds, 0.62 ms each
3.12 seconds, 1.56 ms each
```

(`ignore` throws away an answer, so the instruction has something to
do with it.) Both give 49. Multiplying is about two and a half times as fast, because `power` works for any power, including fractions, and that takes more work.

### Drawing a circle

```logo norun
cs ht
(timeit [repeat 360 [fd 1 rt 1]] 3)
(timeit [repeat 36 [fd 10 rt 10]] 30)
```

```text
1.58 seconds, 527.78 ms each
2.05 seconds, 68.33 ms each
```

Each of these draws a circle; the second is ten times as many circles.
Look at the time each: a 360-sided circle takes about half a second, and a 36-sided one less than a tenth. The first circle runs 720 instructions (360 `fd`s and 360 `rt`s), the second only 72, and every instruction takes time, however small its step. On a small screen, a circle of 36 sides looks just as round.
Fewer, longer lines are one of the easiest ways to speed up a drawing.

## Growing a list

Chapter 14 showed two ways to add to a list: `fput` puts the new item
at the front, and `lput` puts it on the end. Time them, building a list
of 200 numbers:

```logo norun
make "l []
(timeit [make "l fput repcount :l] 200)
make "l []
(timeit [make "l lput repcount :l] 200)
```

```text
0.2 seconds, 1 ms each
2.28 seconds, 11.42 ms each
```

Now build a list twice as long:

```logo norun
make "l []
(timeit [make "l fput repcount :l] 400)
make "l []
(timeit [make "l lput repcount :l] 400)
```

```text
0.4 seconds, 1 ms each
9.83 seconds, 24.58 ms each
```

Look at the time *each*. For `fput` it stays the same however long the
list is. For `lput` it gets longer as the list grows: to put something
on the end, Logo has to copy the whole list, because a list is a chain
that can only be followed from the front. Twice as many items, each
taking twice as long, is about four times as long altogether.

So when you build a long list one item at a time, use `fput`. If you
need the items in the other order, build it with `fput` and use
`reverse` once at the end.

## Lists and arrays

`item` finds an item in a list by counting along the chain from the
front. An array (chapter 20) keeps its items in numbered places, so
`item` goes straight to the right one:

```logo norun
make "nums iseq 1 300
make "a listtoarray :nums
(timeit [ignore item 250 :nums] 300)
(timeit [ignore item 250 :a] 300)
```

```text
1.43 seconds, 4.78 ms each
0.3 seconds, 1 ms each
```

The array is about five times as fast here, and the gap grows with the item number: item 10 of a list is quick, item 1000 is slow. If a program looks things up by number again and again, such
as the squares of a game board, an array is the better choice. If it
mostly works through a list from the front, with `first` and
`butfirst`, a list is just as fast.

## Where to look first

A program is usually slow in one place: the part that runs most
often. In a game, that's the main loop; in a drawing, it's the inner
REPEAT. Speeding up anything else makes little difference.

1. **Find the part that runs most often.** TRACE (chapter 24) shows
   how many times each procedure runs.
2. **Time it** with TIMEIT, on its own.
3. **Try another way**, time that too, and keep the faster one if the
   difference is worth it.
4. **Check it still works** (chapter 22): a fast wrong answer is no
   use.

And don't speed up what's already fast enough. A program that's easy
to read and quick enough is better than one that's hard to read and
slightly quicker.

## When memory runs short

Speed isn't the only limit. Every list and word a program keeps takes
nodes from the workspace, and `nodes` shows how many are still free:

```logo norun
print nodes
```

If a program that builds big lists stops with `Out of space`, first
check it isn't keeping lists it no longer needs: erase a variable with
`ern "name`, or `make "name []`, and the space comes back.

On an X16 with 512 KB of memory you can also give the workspace more
room by leaving out parts of Logo the program doesn't use. Put a file
called `LOGO.CFG` beside `LOGO.PRG`, with this line in it:

```text
leave sound
```

Logo then starts without NOTE, the voices, songs and drums (TONE and
PLAY still work), and the workspace gets about 2,000 more nodes. The
games and 640 by 480 parts can be left out the same way, but on a 512
KB X16 the workspace is already as big as it can be once sound is out.
On an X16 with more memory, the workspace is already that big, so
leaving parts out doesn't change it. The reference's LOGO.CFG entry
lists what each part holds, and UNLOADMODULE and LOADMODULE do the same
while Logo runs.

## Things to try

1. Time `repeat 100 [fd 1]` against `fd 100`. How many instructions
   does each one run?
2. Chapter 16's `reversed` and the built-in `reverse`: time both on a
   20-letter word.
3. Build a list of 300 numbers with `lput`, then with `fput` and one
   `reverse`. Is the second way faster, even with the extra step?
4. Time `print` against `type`, or `show`, for the same list. Is
   printing slow compared with working things out?
