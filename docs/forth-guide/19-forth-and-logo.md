# Forth and Logo

X16 Forth has a sister language on the X16: X16 Logo. Logo is good at
the things Forth makes hard (words and lists, numbers of any size,
programs that read almost like English, trying ideas out quickly), and
Forth is good at what Logo is slow at: tight loops over pixels, notes
or numbers. There is a version of X16 Logo with Forth built in, so one
program can use both: Logo for deciding what happens, Forth for doing
the heavy work. Think of it as Python and C: the quick-to-write
language on the outside, the fast one inside.

This chapter shows how the two fit together. The Logo guide, *Learning
X16 Logo*, teaches Logo itself.

## Forth inside Logo

In Logo with Forth inside, Logo has these words for Forth:

- `FORTH "|text|` runs a line of Forth.
- `FORTHLOAD "file` reads a file of Forth, as `INCLUDE` does.
- `FORTHDEFINE "name n` makes a Forth word into a Logo procedure with n
  inputs.
- `FORTHCALL "name ...` runs a Forth word without defining anything.
- `FORTHARRAY size` makes a Logo array kept in Forth's data space, and
  `FORTHFREE array` gives its room back (Arrays from Logo, below).

Forth inside Logo is the language of part 1 of this guide, but for
`HELP` (Logo's `FORTHHELP "dup` instead), `EDIT` (Logo's `EDITFILE`,
then `FORTHLOAD`), the fast area and far memory. Of part 2 it has, for
now, `SETPIXEL` and `PIXEL` (fast, as in X16 Forth), and `INCLUDE` and
the file words; the rest of the X16's words (the turtle, sound,
sprites, `DIR`) are Logo's to do. There is no `ok` prompt: each
`FORTH` runs a line, and a mistake is a Logo error. It has words of
its own too, for Logo's arrays (below). The *X16 Logo reference* lists
every difference, at the end of its Forth page.

## Inputs and outputs

A Logo procedure made with `FORTHDEFINE` passes its inputs to the Forth
word on the stack, and what the word leaves becomes its output: nothing,
a number, or, when it leaves more than one, a list of them. A Forth
word made in Logo:

```logo
forth "|: sq ( n -- n*n ) dup * ;|
forthdefine "sq 1
print sq 12
```

```text
144
```

The `|` bars around the Forth keep Logo from reading it as Logo (`;`
starts a comment in Logo). Once defined, `SQ` is used like any Logo
procedure, in any Logo expression:

```logo
print (sq 3) + (sq 4)
```

```text
25
```

A Forth error becomes an ordinary Logo error, which Logo's `CATCH` can
catch:

```logo
forth "|: boom ( -- ) 1 0 / ;|
forthdefine "boom 0
boom
```

```text
Forth: Division by zero
```

Ctrl+C stops a Forth word inside Logo just as it stops Logo.

## An example: falling sand

Grains of sand fall from the top of the screen, a pixel at a time,
sliding down the sides of the pile as they land. The falling is a tight
loop over pixels: Forth's work. Choosing which grains fall, from where
and in what colour is the program's logic: Logo's.

The Forth half is a file, `FALL.FS`:

```forth file=FALL.FS
\ FALL.FS: one grain, from the top at x, in a colour, until it settles

\ is the pixel at x y empty (and on the screen)?
: free? ( x y -- flag )
  over 0< 2 pick 319 > or if 2drop false else pixel 0= then ;

variable gx  variable gy  variable gc

\ can it go to dx (-1, 0, 1) on the row below?
: open? ( dx -- flag )  gx @ +  gy @ 1+  free? ;

\ move it there: rub it out, step, draw it again
: step ( dx -- )
  gx @ gy @ 0 setpixel
  gx +!  1 gy +!
  gx @ gy @ gc @ setpixel ;

: fall ( x colour -- )
  gc !  gx !  0 gy !
  gx @ gy @ gc @ setpixel
  begin gy @ 239 < while
    0 open? if 0 step else
    -1 open? if -1 step else
    1 open? if 1 step else exit then then then
  repeat ;
```

It is plain Forth, so it works in X16 Forth on its own too. Ten grains
here make a small pile at the bottom of the screen:

```forth
include FALL.FS
lores clean
: grains ( n -- )  0 do 160 8 fall loop ;
10 grains
160 239 pixel .
```

```text
8
```

The Logo half loads it, and decides everything else:

```logo
to setup
forthload "FALL.FS
forthdefine "fall 2
end

to sand :grains
repeat :grains [fall 158 + random 5 8]
end

to snow :flakes
repeat :flakes [fall random 320 1]
end
```

`SAND` drops brown grains near the middle; `SNOW` drops white flakes
from anywhere along the top. Changing which, where or what colour is a
change to Logo, where it reads easily; the falling itself doesn't
change.

Ten grains take X16 Logo on its own about 16 seconds; with Forth doing
the falling, under a second, nearly as fast as all of it in Forth.

## What can change, on each side

The two languages disagree about changing things. In Forth, anything
in memory can be written over (chapter 8). In Logo, a word or a list
never changes: every operation makes a new one, so Logo shares one
copy freely; only arrays, variables and property lists change.

Between them, numbers cross as copies: a Forth word gets the numbers
on its stack, and nothing it does to them reaches Logo's words or
lists. What it leaves is Logo's output, new numbers for Logo to keep.
Arrays are the exception, with the screen (both draw on the same
pixels): an array crosses by reference, so a Forth word works on
Logo's array itself, and Logo sees what it changes.

## Names on each side

Each language keeps its own names. A Forth word can't see Logo's
variables, nor the inputs of the Logo procedure that called it: what
it needs comes in on the stack. `FORTH "|size .|` after Logo's
`make "size 10` is "Forth: size isn't defined".

Logo has local variables (`LOCAL`, and every procedure's inputs), and
finds a variable among the procedures running at the moment: a
procedure sees its caller's variables. This is *dynamic scope* (the
Logo guide's chapter 36). Forth has only global variables (chapter 6),
so a Forth word called from a Logo procedure that calls itself shares
its variables among all the calls:

```logo
forth "|variable calls  : tally ( -- n ) 1 calls +! calls @ ;|
forthdefine "tally 0
to down :n
if :n = 0 [stop]
print (list :n tally)
down :n - 1
end
down 3
```

```text
3 1
2 2
1 3
```

Each `DOWN` has its own `:n`; all three share `CALLS`.

The two also find a name's meaning at different times. A Forth word
is compiled with the words defined before it, and keeps them (chapter
3). Logo looks a procedure up each time it runs, so a `FORTHDEFINE`
procedure runs the newest Forth word of its name: define `GROW` again
in Forth, and Logo's `GROW` does the new thing. A `FORTHDEFINE`
procedure takes the place of a Logo procedure of the same name, but
not of a primitive: `forthdefine "count 1` is "count is a primitive",
though Forth has its own `COUNT`. Case doesn't matter on either side.
Logo's `ERALL` leaves `FORTHDEFINE` procedures, and Forth's words,
alone.

## Arrays from Logo

A Logo array given to a Forth word arrives as one cell on the stack.
What that cell is depends on where the array keeps its members.

**A FORTHARRAY** keeps them in Forth's data space, side by side, a
cell each, as a table made with `CREATE` and `ALLOT`. The cell is the
first member's address, and `@`, `!` and `CELL+` do the rest, at full
speed. BONUS adds 10 to every member:

```logo
make "scores fortharray 5
setitem 2 :scores 7
forth "|: bonus ( addr n -- ) 0 do dup @ 10 + over ! cell+ loop drop ;|
forthdefine "bonus [array number]
bonus :scores 5
show :scores
```

```text
{10 17 10 10 10}
```

Logo counts from 1 (SETITEM 2 is the second member), and Forth from
the address: the second member is one cell along. A FORTHARRAY of two
or three dimensions is one table, row after row, so in `fortharray
[3 4]` the member in row r and column c, counting from 0, is `r 4 * c
+` cells along:

```logo
make "grid fortharray [3 4]
forth "|: at ( addr r c -- addr' ) swap 4 * + cells + ;|
forth "|: mark ( addr -- ) 1 2 at 99 swap ! ;|
forthdefine "mark [array]
mark :grid
show :grid
```

```text
{{0 0 0 0} {0 0 99 0} {0 0 0 0}}
```

A FORTHARRAY's members can only be Forth's numbers, whole ones from
-32768 to 32767, and its room stays taken until Logo gives it back
with `FORTHFREE`, as `free()` does in C. Afterwards the array is empty,
`{}`, in Logo; a Forth word that kept its address in a variable must
not use it again.

**Any other Logo array**, made with ARRAY, MDARRAY or `{}`, is kept
in Logo's own way, not as a table, and the cell is a number that
stands for it. Forth inside Logo has words for these: `ITEM@` ( arr i
-- x ), `ITEM!` ( x arr i -- ) and `ITEMS` ( arr -- n ), counting from
0, and `2ITEM@`, `3ITEM@` and the rest for MDARRAY's arrays of arrays:

```logo
forth "|: biggest ( arr -- n ) dup 0 item@ over items 1 ?do over i item@ max loop nip ;|
forthdefine "biggest [array]
print biggest {3 9 4}
```

```text
9
```

They find each member as Logo does, a third of a millisecond or more
each, much slower than `@`. For a lot of work on such an array, `ITEMS>CELLS` (
arr addr -- ) copies it into a table, and `CELLS>ITEMS` ( addr arr --
) copies the table back. The Logo guide's chapter 55, [Faster with
Forth](../guide/55-forth.md), has a bigger example, and the *X16 Logo
reference* has every word.

## Fractions between Logo and Forth

Logo has decimals and Forth hasn't, so a fraction goes to Forth as a
fixed-point number ([chapter 18](18-fixed-point.md)): a whole number of 4096ths, say. Two
procedures in Logo with Forth's library do the sums: `FX` turns a Logo
number into 4096ths, rounded, and `UNFX` turns a Forth answer back.
Chapter 18's `FX*` is here as `FXMUL`: Logo reads `fx*` as `FX` and a
multiplication, so a word for Logo needs a name without `*` in it:

```logo
forth "|: fxmul ( a b -- a*b ) m* swap 12 rshift swap 4 lshift or ;|
forthdefine "fxmul 2
print unfx fxmul fx 1.5 fx 2.25
```

```text
3.375
```

`FX` also checks the range: a Forth cell holds -32768 to 32767, which
in 4096ths is -8 to just under 8, and `FX 9` is an error, not a wrong
number. For another scale, give it as a second input, the same for
both: `(FX 12.5 100)` is 1250 hundredths and `(UNFX 1250 100)` is 12.5.

The rest of the program can keep its decimals: a Logo procedure that
converts both ways hides the fixed point completely:

```logo
to multiply :a :b
output unfx fxmul fx :a fx :b
end
```

## Which language for what

| Logo | Forth |
|---|---|
| words, sentences, lists | numbers and memory |
| numbers of any size, and decimals | 16-bit whole numbers (32 with doubles), fractions in fixed point |
| the turtle, sound, sprites, files (Logo's own words) | pixels in tight loops, arithmetic in tight loops |
| trying things out, programs that read like English | speed |

A good way to work: write the whole program in Logo first. If it is too
slow, find the procedure that takes the time (usually a loop drawing
pixels or working through numbers), write it again in Forth, load it
with `FORTHLOAD` and make it a procedure with `FORTHDEFINE`. The rest
of the program doesn't change at all.

## Things to try

1. Write a Forth word `CUBE` and use it from Logo with `FORTHDEFINE`.
2. In X16 Forth, run `FALL` with other colours and places, and fill
   the screen with sand.
3. Change `SNOW` to make the flakes fall only from the left half of
   the screen.
4. Write a Forth word that leaves two numbers, and see the list Logo
   gets back.
5. Make a `fortharray [8 8]` board in Logo, and write a Forth word
   that fills it as a chessboard, 1 and 0 in turn.
