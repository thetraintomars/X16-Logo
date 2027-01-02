# 55. Faster with Forth

<!-- build: forth -->

Chapter 42's chaos game drew a Sierpinski triangle from thousands of
dots. It's a lovely picture, but it's slow to watch: a thousand dots
take X16 Logo about ten seconds. This chapter makes the same picture
about 25 times faster, by moving the one procedure that does the work
into another language, Forth, and keeping the rest in Logo.

This chapter needs a different version of X16 Logo: **Logo with Forth
inside**. Ordinary X16 Logo leaves Forth out, to keep its memory for
Logo; the project's README says how to get the version with Forth. To
see which one you have, type:

```logo
forth "|2 3 + . cr|
```

```text
5
```

If Logo says it doesn't know how to FORTH, you have ordinary Logo.

## Why some Logo is slow

Every time Logo runs a line, it works it out afresh: it looks up each
name, finds each procedure, checks what kind of thing each input is,
and makes new lists and numbers as it goes. That's what makes Logo
easy to use. Numbers can be as big as you like, or have decimals;
lists can hold anything; you can change a procedure and try it at once.
But it all takes time, and in a loop that runs thousands of times, the
time adds up.

Forth works the other way round. When you define a word in Forth, it
is turned straight into the X16's own machine code, so running it
looks nothing up. Its numbers are only whole numbers, from -32768 to
32767, the kind the X16 handles fastest. Forth is much faster, but
harder to read and much less forgiving.

So don't write whole programs in Forth. Write them in Logo, find the
one loop that is too slow, and move only that.

## Just enough Forth

Forth has a book of its own, *Learning X16 Forth*. Here is just enough
of it to move a procedure.

**The stack.** Forth keeps numbers on a *stack*, a pile where the last
number put on is the first taken off. A number on its own goes onto the
stack; a word takes its inputs off the stack and puts its answer back.
So the numbers come first and the word after them: `2 3 +` puts 2 and 3
on the stack, and `+` takes them off and puts back 5. `.` takes a
number off and prints it, and `CR` starts a new line. That's what the
line above did.

**The bars.** `FORTH` runs a line of Forth, given as a Logo word. The
`|` bars around it keep Logo from reading the Forth as Logo, which
matters: in Logo `;` starts a comment, and in Forth it ends a
definition.

**Defining a word.** `:` starts a new word, then comes its name, then
what it does, and `;` ends it. The part in round brackets is a
*comment* (Forth skips it) showing what the word takes off the stack
and what it leaves: here one number, and its double.

```logo
forth "|: double ( n -- n*2 ) 2 * ;|
forth "|21 double . cr|
```

```text
42
```

**Using it from Logo.** `FORTHDEFINE` makes a Forth word into a Logo
procedure. Give it the word's name and how many inputs it takes. Its
inputs go onto Forth's stack, and what the word leaves is the output:

```logo
forthdefine "double 1
print double 21
print (double 10) + 1
```

```text
42
21
```

From now on `DOUBLE` is used like any other Logo procedure. Forth
only knows whole numbers, so an input with decimals is a mistake:

```logo error
print double 2.5
```

```text
Forth: double doesn't like 2.5 as input
```

`ROUND` or `INT` makes it a whole number first.

**A few more Forth words.** These are all this chapter uses:

| Forth | What it does | In Logo |
|---|---|---|
| `+ - * /` | arithmetic on the top two numbers | `+ - * /` (with whole numbers) |
| `2/` | halves a number (whole numbers only) | `int :n / 2` |
| `dup` | copies the top number | |
| `variable x` | makes a variable called `x` | `make "x 0` |
| `x @` | the value of `x` | `:x` |
| `5 x !` | puts 5 in `x` | `make "x 5` |
| `n 0 do ... loop` | does the middle n times | `repeat n [...]` |
| `x y colour setpixel` | colours a pixel | `(setpixel x y colour)` |

`FORTHHELP` tells you about any Forth word, the way `HELP` does about
Logo's: `forthhelp "dup`. In the editor, F1 does the same for the word
under the cursor when the file's name ends in .FS.

## The slow procedure

Here is chapter 42's chaos game again:

```logo
to chaos :dots
localmake "corners [[160 10] [10 229] [309 229]]
localmake "x 160
localmake "y 120
repeat :dots [
  localmake "c pick :corners
  make "x (:x + first :c) / 2
  make "y (:y + last :c) / 2
  (setpixel :x :y 7)
]
end
```

Chapter 28's TIMEIT shows how slow it is:

```logo norun
clearscreen hideturtle
timeit [chaos 1000]
```

```text
10.07 seconds
```

That's 10 ms for each dot: picking a corner from a list, two sums with
decimals, and a SETPIXEL, each worked out afresh every time round.

## Moving it into Forth

The Forth version is a file, `CHAOS.FS`, on the SD card beside Logo.
Type it into any text editor, or copy it from `examples/guide/CHAOS.FS`.
In Forth a line starting with `\` is a comment.

```forth file=CHAOS.FS
\ CHAOS.FS: the chaos game's dots, for chapter 55

\ Forth has no RANDOM, so here is one: each new number is worked
\ out from the last, kept in SEED. RANDOM ( n -- r ) gives 0 to n-1.
variable seed  1234 seed !
: random ( n -- r )  seed @ 31421 * 6927 + dup seed !  um* nip ;

\ the corners: a table of the three x's, and one of the three y's
create xs  160 , 10 , 309 ,
create ys  10 , 229 , 229 ,

variable x  variable y

\ DOTS ( n -- ) draws n dots of the chaos game
: dots ( n -- )
  160 x !  120 y !
  0 do
    3 random cells
    dup xs + @  x @ + 2/  x !
    ys + @  y @ + 2/  y !
    x @ y @ 7 setpixel
  loop ;

\ CORNER ( i x y -- ) moves corner i (0, 1 or 2) to x y
: corner ( i x y -- )  rot cells  tuck ys + !  xs + ! ;
```

Piece by piece, against the Logo:

- **RANDOM.** Logo's `pick` chooses at random; Forth has no random
  numbers, so the file makes its own. You don't need to follow how it
  works: each number is made from the one before by multiplying and
  adding, which jumbles it well enough for a game.
- **The corners.** Logo kept them in a list of lists. Forth keeps them
  in two *tables*, rows of numbers in memory: `CREATE XS` names a table
  and each `,` puts a number in the next place. `3 RANDOM CELLS` turns
  a corner number (0, 1 or 2) into how far along the tables to look, so
  `XS + @` is that corner's x and `YS + @` its y.
- **The halfway point.** `X @ + 2/` adds the corner's x to the dot's x
  and halves it, which is `(:x + first :c) / 2` in whole numbers.
  `X !` puts it back in `X`. (`DUP` kept a copy of how far along the
  tables to look, so that it is still there for `YS`.)
- **The loop.** `0 DO ... LOOP` is REPEAT: it runs as many times as
  the number on the stack, here the input to `DOTS`.
- **The dot.** `X @ Y @ 7 SETPIXEL` is `(setpixel :x :y 7)`.

`CORNER` is for later. Now load the file into Forth with `FORTHLOAD`,
and make its words Logo procedures:

```logo
forthload "CHAOS.FS
forthdefine "dots 1
forthdefine "corner 3
```

And time it again:

```logo norun
clearscreen hideturtle
timeit [dots 1000]
timeit [dots 10000]
```

```text
0.4 seconds
3.95 seconds
```

0.4 ms a dot, 25 times faster: ten thousand dots in the time a
thousand took before. Twenty thousand fill in the triangle:

```logo
clearscreen hideturtle
dots 20000
```

<!-- picture: forth-chaos -->

![The Sierpinski triangle in yellow dots](img/forth-chaos.png)

The picture is the same one chapter 42 drew. Forth's dots land on
whole pixels a little differently, because it halves in whole numbers,
but the triangles inside triangles are all there.

## Logo decides, Forth works

The corners are set in the Forth file, but deciding where they go is
the kind of thing that's easier in Logo. `CORNER` lets Logo move them:
`corner 0 160 10` puts corner 0 at (160, 10). Here is a Logo procedure
that makes the corners of any triangle, pointing any way, using the
turtle's own way of finding places (chapter 8):

```logo
to triangle :size :heading
penup home setheading :heading
repeat 3 [
  forward :size
  corner repcount - 1 round 160 + xcor round 120 - ycor
  back :size right 120
]
end
```

Logo's turtle measures from the middle of the screen with y going up,
and pixels from the top left with y going down, so `160 + xcor` and
`120 - ycor` change one into the other; `ROUND` makes them whole
numbers for Forth. Now two triangles, one pointing up and one down:

```logo
clearscreen hideturtle
triangle 110 0 dots 6000
triangle 110 180 dots 6000
```

<!-- picture: forth-chaos-two -->

![Two Sierpinski triangles, one pointing up and one down, making a star](img/forth-chaos-two.png)

Logo did the geometry, with the turtle; Forth did the six thousand
dots. Both triangles are yellow, because the colour is written into
the Forth. That would be a good thing for Logo to decide too (Things
to try, below).

## What goes across

Whole numbers cross between the two languages, and arrays of them
(below): Logo's words, lists and decimals stay in Logo. What a Forth
word leaves on the stack becomes its output in Logo: nothing, a
number, or, if it leaves more than one, a list of them.

A Forth word that leaves two numbers gives Logo a list:

```logo
forth "|: halves ( n -- a b ) dup 2/ swap 2/ 2/ ;|
forthdefine "halves 1
show halves 100
```

```text
[50 25]
```

`FORTHCALL` runs a Forth word without making a procedure for it.
Without round brackets it takes only the name:

```logo
show (forthcall "double 8)
```

```text
16
```

A mistake in Forth becomes a Logo error, which CATCH (chapter 26) can
catch like any other:

```logo
forth "|: boom ( -- ) 1 0 / ;|
forthdefine "boom 0
catch "error [boom]
show error
```

```text
[7 Forth: Division by zero [] []]
```

The message starts with `Forth:`, so you can tell which language it
came from. The two empty lists are where Logo would say which procedure
and line it happened in: the mistake was inside Forth, not in Logo.

A Forth word that runs too long stops with Ctrl+C, as a Logo procedure
does.

### Decimals

Forth has no decimals, but it can still work with fractions: it
counts in small pieces, such as 4096ths, so that 1.5 is the whole
number 6144. This is called *fixed point*, and chapter 18 of
[Learning X16 Forth](../forth-guide/18-fixed-point.md) explains it in
full: choosing the size of the pieces, multiplying and dividing,
sines and cosines, a spinning cube and a fractal.

Two library procedures make the crossing. `FX` turns a Logo number
into 4096ths, rounded, and `UNFX` turns a Forth answer back into a
decimal. Here `FXMUL`, a Forth word, multiplies two numbers in
4096ths. (The Forth guide calls it `FX*`, but Logo would read `fx*` as
FX followed by a multiplication, so from Logo it needs a name without
the `*`.)

```logo
forth "|: fxmul ( a b -- a*b ) m* swap 12 rshift swap 4 lshift or ;|
forthdefine "fxmul 2
print fx 1.5
print unfx fxmul fx 1.5 fx 2.25
```

```text
6144
3.375
```

A Forth number goes up to 32767, so in 4096ths the largest is just
under 8. FX says so, instead of sending Forth a wrong number:

```logo error
print fx 9
```

```text
fx doesn't like 9 as input
```

For other pieces, give their size as a second input to both:
`(fx 12.5 100)` is 1250 hundredths, and `(unfx 1250 100)` is 12.5. A
Logo procedure that converts both ways keeps the rest of the program
in decimals:

```logo
to multiply :a :b
output unfx fxmul fx :a fx :b
end
```

```logo
print multiply 0.5 -3
```

```text
-1.5
```

## Whose names are whose

Logo and Forth keep their names apart. A Forth word can't see Logo's
boxes, not even the inputs of the procedure that called it. What it
needs has to come in as inputs, on the stack:

```logo error
make "size 10
forth "|size .|
```

```text
Forth: size isn't defined
```

Forth's variables are all global, like the boxes MAKE makes outside a
procedure (chapter 12): Forth has nothing like LOCAL. So a Forth
variable is shared by every call of a word, even when the calls come
from a Logo procedure that calls itself (chapter 10):

```logo
forth "|variable calls  : tally ( -- n ) 1 calls +! calls @ ;|
forthdefine "tally 0
```

```logo
to down :n
if :n = 0 [stop]
print (list :n tally)
down :n - 1
end
```

```logo
down 3
```

```text
3 1
2 2
1 3
```

Each DOWN has its own `:n`, but all three share `CALLS`. A number that
belongs to one call should go to Forth as an input, not in a variable.

A FORTHDEFINE procedure lives among Logo's names. It takes the place
of a Logo procedure with the same name, but it can't have a
primitive's name. Forth has a word called COUNT, and so does Logo:

```logo error
forthdefine "count 1
```

```text
count is a primitive
```

The two languages also find a name's meaning at different times.
Logo looks each time the procedure runs, so a FORTHDEFINE procedure
always runs the newest Forth word of its name:

```logo
forth "|: grow ( n -- n ) 2 * ;|
forthdefine "grow 1
print grow 5
forth "|: grow ( n -- n ) 10 * ;|
print grow 5
```

```text
10
50
```

Forth looks when a word is compiled: a Forth word that used the first
GROW keeps using it. ERALL leaves FORTHDEFINE procedures alone, as it
leaves primitives, and Forth's words too.

## Arrays: many numbers at once

A Forth word's inputs are a few numbers on the stack. A program with a
hundred snowflakes, each with an x and a y, has two hundred numbers:
too many for the stack, but just right for an array (chapter 20). An
array goes across to Forth whole, and not as a copy: Forth works on
Logo's array itself, and Logo sees every change.

Here is the snow in Logo. `MDARRAY [100 2]` makes an array of 100
rows of 2 boxes each, and `MDITEM [5 2]` and `MDSETITEM [5 2]` read
and change row 5's second box. Each row is a flake, its x then its y.
FALL moves every flake down a pixel, rubbing it out and drawing it
again, and one that reaches the bottom starts again at the top:

```logo
to newsnow :n
localmake "s mdarray list :n 2
for (list "i 1 :n) [
  mdsetitem (list :i 1) :s random 320
  mdsetitem (list :i 2) :s random 240
]
output :s
end

to fall :s :n
for (list "i 1 :n) [
  localmake "x mditem (list :i 1) :s
  localmake "y mditem (list :i 2) :s
  (setpixel :x :y 0)
  make "y remainder :y + 1 240
  (setpixel :x :y 7)
  mdsetitem (list :i 2) :s :y
]
end
```

```logo norun
make "snow newsnow 100
clearscreen hideturtle
timeit [repeat 10 [fall :snow 100]]
```

```text
8.65 seconds
```

Nearly a second for every step of the snow: far too slow to watch.

### An array kept for Forth

`FORTHARRAY` makes an array that lives in Forth's own memory. Give it
the size as MDARRAY is given it. To Logo it is an array like any
other, which MDITEM and MDSETITEM read and change, and SHOW shows:

```logo
make "snow fortharray [100 2]
for [i 1 100] [
  mdsetitem (list :i 1) :snow random 320
  mdsetitem (list :i 2) :snow random 240
]
print count :snow
```

```text
100
```

Its members can only be Forth's kind of number, whole ones from
-32768 to 32767:

```logo error
mdsetitem [1 1] :snow 2.5
```

```text
mdsetitem doesn't like 2.5 as input
```

To Forth, it is a table of numbers in memory, like the corners in
`CHAOS.FS`: the first flake's x, then its y, then the next flake's x
and y, and so on, each number one *cell* (two bytes) along from the
one before. A Forth word given the array gets where the table starts,
and `@` and `!` read and write it:

```forth file=SNOW.FS
\ SNOW.FS: the snow falling, for chapter 55

\ FALL ( addr n -- ) moves n flakes, from the table at addr, down a
\ pixel: x then y for each flake, a cell each
: fall ( addr n -- )
  0 do
    dup @  over cell+ @        \ this flake's x and y
    2dup 0 setpixel            \ rubbed out
    1+ dup 240 = if drop 0 then
    tuck 7 setpixel            \ drawn again, a pixel down
    over cell+ !               \ its new y into the table
    2 cells +                  \ on to the next flake
  loop drop ;
```

`FORTHDEFINE` can be given a list of the inputs' kinds instead of how
many there are: here an array and a number. The Forth FALL takes the
place of the Logo one, and is used the same way:

```logo
forthload "SNOW.FS
forthdefine "fall [array number]
clearscreen hideturtle
repeat 240 [fall :snow 100]
```

```logo norun
timeit [repeat 10 [fall :snow 100]]
```

```text
0.14 seconds
```

About 60 times faster: the snow falls smoothly now. And the array is
still Logo's too. Logo made the flakes, and can look at them any time:
after 240 steps, each is back where it started.

### An array you already have

Any Logo array can go to a Forth word, not only a FORTHARRAY: a
program may already have one, made with ARRAY, MDARRAY or `{}`. Forth
can't read such an array with `@`, because Logo keeps it in its own
way, so Forth inside Logo has words of its own for it:

| Forth | What it does | In Logo |
|---|---|---|
| `arr i item@` | member i | `item :i :arr` |
| `x arr i item!` | puts x in member i | `setitem :i :arr :x` |
| `arr items` | how many members | `count :arr` |
| `arr i j 2item@` | a member of an array of arrays | `mditem (list :i :j) :arr` |

Forth counts members from 0, so member 0 is Logo's first, whatever
the array's origin. TOTAL adds up an array:

```logo
forth "|: total ( arr -- n ) 0 over items 0 do over i item@ + loop nip ;|
forthdefine "total [array]
print total {10 20 30}
```

```text
60
```

These words find each member as Logo does, so they are slower than
`@`: the snow's FALL written with them (the first program's MDARRAY,
with `2ITEM@` and `2ITEM!`) takes 0.25 seconds a step, about 3 times
faster than Logo, where the FORTHARRAY took 0.014. The X16 Logo
reference's Forth page has the rest of them, among them `ITEMS>CELLS`
and `CELLS>ITEMS`, which copy a whole array into a Forth table and
back.

### Giving the room back

A FORTHARRAY takes room in Forth's memory, and Logo's RECYCLE can't
give it back, because Logo doesn't look after that memory. When a
program has finished with one, `FORTHFREE` gives its room back, for
the next FORTHARRAY to use. The array becomes empty, so it can't be
used by mistake:

```logo
make "old fortharray 1000
forthfree :old
show :old
```

```text
{}
```

A program that makes its arrays once, at the start, doesn't need
FORTHFREE. One that keeps making new ones does, or Forth's memory runs
out ("Forth: Data space full").

## Which language for what

| Logo | Forth |
|---|---|
| words, sentences and lists | whole numbers, tables of them (FORTHARRAY) |
| numbers of any size, and decimals | -32768 to 32767, and fractions in fixed point (FX, UNFX) |
| the turtle, sound, sprites and files | pixels and arithmetic, many times over |
| trying ideas out, programs that read like English | speed |

The way to work:

1. **Write it all in Logo**, and get it right.
2. **Find the slow part** with TIMEIT (chapter 28): almost always one
   loop, run thousands of times.
3. **Write that loop again in Forth**, in a file, as one word whose
   inputs and outputs are whole numbers.
4. **FORTHLOAD the file and FORTHDEFINE the word**: the rest of the
   program doesn't change.
5. **Time it again**, and check the answer is the same.

The project's `demos/sand` folder has a bigger example: grains of sand
falling and piling up, the same program in Logo, in Logo with Forth,
and all in Forth.

## Things to try

1. Write a Forth word `CUBE` ( n -- n*n*n ) and use it from Logo:
   `print cube 5`. (`DUP DUP * *` is one way.)
2. Give `DOTS` a second input, the colour, so that Logo's
   `dots 6000 2` draws in red. (In Forth, keep the colour in a
   variable, as `X` and `Y` are kept.)
3. Make a Logo procedure that draws ten small triangles in random
   places with `TRIANGLE` and `DOTS`.
4. Give each flake a speed of its own: keep a third number for each
   flake in the FORTHARRAY, 1 or 2 (`fortharray [100 3]`, and `3
   cells +` on to the next flake), and make FALL add it to y. Keep
   the y under 240 with `240 mod` instead of the test for 240.
5. Time chapter 42's MANDELBROT procedure for a few rows. Why would it
   be harder to move into Forth? (Think about its numbers.) Chapter 18
   of *Learning X16 Forth* shows how, and its last exercise is the
   Mandelbrot set in Forth: try it, then make it a Logo procedure with
   FORTHDEFINE, its inputs made with FX.
