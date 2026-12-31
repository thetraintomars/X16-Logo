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

In Logo with Forth inside, Logo has four words for Forth:

- `FORTH "|text|` runs a line of Forth.
- `FORTHLOAD "file` reads a file of Forth, as `INCLUDE` does.
- `FORTHDEFINE "name n` makes a Forth word into a Logo procedure with n
  inputs.
- `FORTHCALL "name ...` runs a Forth word without defining anything.

Forth inside Logo is the language of part 1 of this guide, but for
`HELP` (Logo's `FORTHHELP "dup` instead), `EDIT` (Logo's `EDITFILE`,
then `FORTHLOAD`), the fast area and far memory. Of part 2 it has, for
now, `SETPIXEL` and `PIXEL` (fast, as in X16 Forth), and `INCLUDE` and
the file words; the rest of the X16's words (the turtle, sound,
sprites, `DIR`) are Logo's to do. There is no `ok` prompt: each
`FORTH` runs a line, and a mistake is a Logo error. The *X16 Logo
reference* lists every difference, at the end of its Forth page.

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

Between them, only numbers cross, and they cross as copies: a Forth
word gets the numbers on its stack, and nothing it does reaches
Logo's words, lists or arrays. What it leaves is Logo's output, new
numbers for Logo to keep. (The screen is the exception: both draw on
the same pixels.)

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
