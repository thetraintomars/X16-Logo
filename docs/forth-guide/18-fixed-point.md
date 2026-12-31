# Fractions with whole numbers

X16 Forth's numbers are whole numbers: 7, -300, 32767. There are no
decimals like 2.5 or 0.75, and `7 2 /` is 3. Yet games need half a
pixel, prices need cents, and drawings need sines and cosines, which
are all fractions. This chapter shows how Forth programs have always
handled them: with *fixed point*, whole numbers that stand for
fractions. It is how most games on 8-bit computers moved, turned and
drew, and it is fast.

## The idea: agree a scale

Count in hundredths, and 12.50 is the whole number 1250. 0.05 is 5,
and 3 is 300. Nothing about the number says it is hundredths: you and
your program agree on it, and the *scale*, 100 here, stays the same
everywhere.

To see one, a word prints a number with a point that many places from
the right. It uses pictured numbers (chapter 8): `#` gives one digit,
`HOLD` puts in the point, `SIGN` the minus:

```forth
: .dec ( n places -- )
  >r dup abs 0 <# r> 0 ?do # loop [char] . hold #s rot sign #> type space ;
1250 2 .dec  -5 2 .dec  300 2 .dec
```

```text
12.50 -0.05 3.00
```

Adding and subtracting work just as they did, because both numbers
are hundredths. Multiplying by a whole number works too:

```forth
1250 199 + 2 .dec
1250 3 * 2 .dec
```

```text
14.49
37.50
```

Multiplying two fractions needs one more step. 2.50 × 1.50 is 3.75,
but 250 × 150 is 37500: in ten-thousandths, because the scales
multiplied too. Dividing by 100 brings it back to hundredths. `*/`
( a b c -- a*b/c ) does both, and keeps the big number in between as a
double (chapter 8), so it doesn't overflow:

```forth
250 150 100 */ 2 .dec
```

```text
3.75
```

Dividing is the other way round: multiply by 100 first, then divide,
so 3.75 ÷ 1.50 is 375 × 100 ÷ 150:

```forth
375 100 150 */ 2 .dec
```

```text
2.50
```

### Rounding

`*/` cuts off what is left over instead of rounding. Adding 8.25% tax
to 19.99 is 19.99 × 1.0825 = 21.639..., which should be 21.64:

```forth
1999 10825 10000 */ 2 .dec
```

```text
21.63
```

The tax rate is in ten-thousandths (1.0825 is 10825) because
hundredths can't hold it; the 10000 brings the answer back to
hundredths. To round, add half of what you divide by before dividing.
`M*` multiplies into a double, `M+` adds a number to a double, and
`SM/REM` divides a double, leaving the remainder under the answer:

```forth
: */r ( a b c -- a*b/c, rounded )  >r m* r@ 2/ m+ r> sm/rem nip ;
1999 10825 10000 */r 2 .dec
```

```text
21.64
```

(This rounds positive numbers; a negative one would need half
*taken away*.)

## A simple example: temperatures

Fahrenheit is Celsius × 9/5 + 32. In tenths of a degree, 37.0 °C is
370, and the 32 becomes 320:

```forth
: c>f ( c -- f )  9 5 */ 320 + ;
370 c>f 1 .dec  -400 c>f 1 .dec
```

```text
98.6 -40.0
```

A table, every 10 degrees:

```forth
: temps ( -- )
  401 -100 do  i 1 .dec ." C is " i c>f 1 .dec ." F" cr  100 +loop ;
temps
```

```text
-10.0 C is 14.0 F
0.0 C is 32.0 F
10.0 C is 50.0 F
20.0 C is 68.0 F
30.0 C is 86.0 F
40.0 C is 104.0 F
```

## Typing fractions in

Forth reads `12.50` as a mistake, not a number. A program that wants
fractions from the keyboard reads them as text and works the number
out itself. `FIX` turns a string like "12.5" into hundredths: digits
build up the number as `10 *` and add; the point starts the count of
places after it; a third place and more are ignored; and if there were
fewer than two places, it makes up the zeros. Nothing at all is 0:

```forth
variable places   \ digits after the point so far; -1 before it
: fix ( addr len -- hundredths )
  dup 0= if nip exit then           \ nothing typed: 0
  -1 places !
  over c@ [char] - = dup >r if 1 /string then
  0 rot rot  over + swap ?do
    i c@ [char] . = if 0 places ! else
      places @ 2 < if
        10 *  i c@ [char] 0 - +
        places @ 0< 0= if 1 places +! then
      then
    then
  loop
  2 places @ 0 max ?do 10 * loop
  r> if negate then ;
s" 12.5" fix .  s" -0.75" fix .  s" 3" fix .  s" 2.999" fix .  s" " fix .
```

```text
1250 -75 300 299 0
```

`1 /string` (chapter 8) steps past the minus sign, and `>R` keeps
whether there was one until the end. With `ACCEPT`, the person at the
keyboard can type a price:

```forth
create typed 20 allot
: ask ( -- hundredths )  ." Price? " typed 20 accept typed swap fix ;
ask 10825 10000 */r 2 .dec
```

<!-- input: 12.75 -->

```text
Price? 12.75
13.80
```

## Choosing the scale

The scale decides two things: the smallest step (with hundredths,
0.01) and the largest number. A cell holds -32768 to 32767, so with
hundredths the largest is 327.67. A bigger scale gives finer steps but
less room:

| Scale | Smallest step | Range |
|---|---|---|
| 10 | 0.1 | -3276.8 to 3276.7 |
| 100 | 0.01 | -327.68 to 327.67 |
| 1000 | 0.001 | -32.768 to 32.767 |
| 256 | about 0.004 | -128 to 127.99 |
| 4096 | about 0.00024 | -8 to 7.9998 |

Too big a number doesn't stop with an error: it turns into a wrong
one. 200.00 + 200.00 is 400.00, past 327.67, and wraps round to a
negative number:

```forth
20000 20000 + 2 .dec
```

```text
-255.36
```

`*/` can't wrap its answer, so when that is too big it gives -1
(-0.01 here) instead, just as wrong.

So pick a scale that holds the biggest number the program will meet,
in between steps as well as at the end. When nothing fits, the double
numbers of chapter 8 hold over two billion, and `M*/` ( d n1 n2 -- d )
is the double's `*/`.

Scales of 10, 100 or 1000 are easy to read and print. Scales that are
powers of 2, like 256 or 4096, are faster, as the next part shows, and
are what games and drawings use.

## Fast fixed point: 4096ths

Dividing takes the 6502 a long time: it has no instruction for it, so
every `/` and `*/` is a loop. But dividing by 4096, which is 2 × 2 × ...
twelve times, is the same as moving the bits 12 places to the right,
and `RSHIFT` does that quickly. With 4096 as 1.0, multiplying two
fractions is `M*` (a double, so nothing overflows) and then a shift of
that double 12 places right. A double is two cells, the low one under
the high one, so the shift takes the top 4 bits of the low cell and
the low 12 of the high one:

```forth
4096 constant one
: fx* ( a b -- a*b )  m* swap 12 rshift swap 4 lshift or ;
: fx/ ( a b -- a/b )  one swap */ ;
: fx. ( n -- )  10000 one */ 4 .dec ;
one 2/ fx.  -2048 fx.  6144 6144 fx* fx.  6144 8192 fx/ fx.
```

```text
0.5000 -0.5000 2.2500 0.7500
```

`ONE 2/` is 0.5, 6144 is 1.5, and 8192 is 2. `FX.` prints a 4096th as
a decimal: it turns it into ten-thousandths with `*/` and prints four
places. (It cuts off, so `154 fx.` is 0.0375 though 154/4096 is
0.03759...)

`FX*` also multiplies a whole number by a fraction and gives a whole
number: 100 × 0.5 is 50. That is most of what a drawing needs: pixels
are whole numbers, and only the sines, cosines and speeds are
fractions.

```forth
100 one 2/ fx* .
```

```text
50
```

How much faster? A thousand multiplications take 0.16 seconds with
`FX*` and 0.23 with `4096 */`, loop included. Not a huge difference
for one, but a drawing does thousands.

## Moving by fractions: a thrown ball

A ball moving 1.5 pixels a step can't be drawn at 1.5, but it can be
*kept* at 1.5 and drawn at the nearest whole pixel. Here the ball's
place and speed are in 64ths of a pixel, and gravity adds 4/64 of a
pixel a step to its speed downwards. Nothing multiplies: fixed point
needs only `+` here, and `/` to find the pixel:

```forth
64 constant px
variable bx  variable by  variable vx  variable vy
: ball ( vx vy -- )
  vy ! vx !  0 bx !  239 px * by !
  begin
    bx @ px /  by @ px /  7 setpixel
    vx @ bx +!  vy @ by +!  4 vy +!
  by @ 239 px * >  bx @ 319 px * >  or until ;
lores clean fullscreen
50 -200 ball  100 -250 ball  150 -300 ball
```

<!-- picture: forth-ball -->

![Three dotted curves of thrown balls, rising and falling](img/forth-ball.png)

The dots are close together at the top, where the ball is slow, and
far apart where it is fast. Arcade games keep positions like this, a
few bits of each number below the pixel, so things can move at any
speed, not only whole pixels a frame.

## Sines and cosines

Turning needs sines and cosines. Without decimals, the usual way is a
table: the sine of each degree from 0 to 90, in 4096ths, worked out
once on another computer (or with a calculator) and typed in:

```forth
create sines
0 , 71 , 143 , 214 , 286 , 357 , 428 , 499 , 570 , 641 ,
711 , 782 , 852 , 921 , 991 , 1060 , 1129 , 1198 , 1266 , 1334 ,
1401 , 1468 , 1534 , 1600 , 1666 , 1731 , 1796 , 1860 , 1923 , 1986 ,
2048 , 2110 , 2171 , 2231 , 2290 , 2349 , 2408 , 2465 , 2522 , 2578 ,
2633 , 2687 , 2741 , 2793 , 2845 , 2896 , 2946 , 2996 , 3044 , 3091 ,
3138 , 3183 , 3228 , 3271 , 3314 , 3355 , 3396 , 3435 , 3474 , 3511 ,
3547 , 3582 , 3617 , 3650 , 3681 , 3712 , 3742 , 3770 , 3798 , 3824 ,
3849 , 3873 , 3896 , 3917 , 3937 , 3956 , 3974 , 3991 , 4006 , 4021 ,
4034 , 4046 , 4056 , 4065 , 4074 , 4080 , 4086 , 4090 , 4094 , 4095 ,
4096 ,
```

The rest of the circle comes from the first quarter. From 90 to 180
degrees the sine falls back the way it rose, so the sine of 120 is the
sine of 60; from 180 to 360 it is the same again with a minus sign.
And a cosine is the sine 90 degrees further on:

```forth
: quarter ( 0-90 -- n )  cells sines + @ ;
: sin ( degrees -- n )
  360 mod dup 0< if 360 + then      \ now 0 to 359
  dup 180 < if
    dup 90 > if 180 swap - then quarter
  else
    180 -  dup 90 > if 180 swap - then quarter negate
  then ;
: cos ( degrees -- n )  90 + sin ;
30 sin fx.  45 sin fx.  60 cos fx.  210 sin fx.  -90 sin fx.  1000 sin fx.
```

```text
0.5000 0.7070 0.5000 -0.5000 -1.0000 -0.9848
```

`MOD` keeps the sign of the number it divides, so -90 360 mod is
still -90; adding 360 makes it 270.

### Points round a circle

A point r pixels from the middle at an angle is r × cos across and
r × sin up. Up is *minus* on the screen, where y counts down:

```forth
: spot ( r degrees -- x y )
  2dup cos fx* 160 +  rot rot sin fx*  120 swap - ;
100 0 spot . .  100 90 spot . .
```

```text
120 260 20 160
```

(`. .` prints y first, the top of the stack.) A clock face is twelve
spots, and its hands are lines from the middle:

```forth
: blob ( x y colour -- )
  >r  over 2 - over 2 -  2swap 2 + swap 2 + swap  r> fillrect ;
: hand ( r degrees colour -- )  >r 160 120 2swap spot r> line ;
: face ( -- )  360 0 do 100 i spot 1 blob 30 +loop ;
clean face  60 90 7 hand  90 30 3 hand
```

<!-- picture: forth-clock -->

![A clock face of twelve white dots, with a short yellow hand pointing up and a long cyan hand pointing to two o'clock](img/forth-clock.png)

Angles here go round anticlockwise from three o'clock, as in maths:
90 is straight up, 30 is two o'clock.

## A cube in 3D

A cube has eight corners, each 1 or -1 across (x), up (y) and away
(z), and twelve edges joining them. Both are tables:

```forth
create corners
-1 , -1 , -1 ,   1 , -1 , -1 ,   1 , 1 , -1 ,   -1 , 1 , -1 ,
-1 , -1 ,  1 ,   1 , -1 ,  1 ,   1 , 1 ,  1 ,   -1 , 1 ,  1 ,
create edges
0 , 1 ,  1 , 2 ,  2 , 3 ,  3 , 0 ,  4 , 5 ,  5 , 6 ,  6 , 7 ,  7 , 4 ,
0 , 4 ,  1 , 5 ,  2 , 6 ,  3 , 7 ,
60 value size
: corner ( n -- x y z )
  3 * cells corners +
  dup @ size *  over cell+ @ size *  rot 2 cells + @ size * ;
```

To see it from an angle, turn each corner. Turning round the up line
(the y axis) by an angle mixes x and z:
x becomes x × cos + z × sin, and z becomes z × cos − x × sin.
Turning round the across line (the x axis) mixes y and z the same way.
The sines and cosines are worked out once per drawing and kept:

```forth
variable ca  variable sa  variable cb  variable sb
: angles ( ay ax -- )  dup cos cb ! sin sb !  dup cos ca ! sin sa ! ;
: turn-y ( x y z -- x y z )
  >r swap  dup ca @ fx*  r@ sa @ fx* +
  r> ca @ fx*  rot sa @ fx* -  >r swap r> ;
: turn-x ( x y z -- x y z )
  >r  dup cb @ fx*  r@ sb @ fx* -
  swap sb @ fx*  r> cb @ fx* + ;
```

Further away looks smaller: *perspective*. x and y are multiplied by
400 / (400 + z), which `*/` does with no fractions at all. Then each
flattened corner is kept in a table, two cells each, with `2!`:

```forth
create flat 16 cells allot
: flatten ( x y z -- x y )
  400 + >r  400 r@ */ 120 swap -  swap 400 r> */ 160 +  swap ;
: view ( ay ax -- )
  angles  8 0 do  i corner turn-y turn-x flatten  i 2* cells flat + 2!  loop ;
: point ( n -- x y )  2* cells flat + 2@ ;
: wire ( colour -- )
  12 0 do  i 2* cells edges + 2@ >r point r> point 4 pick line  loop drop ;
clean 30 20 view 1 wire
```

<!-- picture: forth-cube -->

![A white wire cube seen from above and to one side, its near face larger than its far one](img/forth-cube.png)

The near side is bigger than the far side, as your eye sees it. To
spin it, draw in XOR (chapter 12), draw again to take it away, and
turn a little:

```forth
: spin ( -- )
  true setxor  360 0 do  i 20 view 7 wire 7 wire  5 +loop  false setxor ;
spin
```

On the X16 it turns at about 7 pictures a second: the whole turn, 72
pictures, takes ten seconds. Working out the eight corners takes a
twentieth of a second; most of the time goes on drawing the lines,
twice each.

## A fractal fern

A *fractal* is a shape made of smaller copies of itself. This fern is
built from four rules, each moving a point a little: one makes the
stem, one makes the fern a copy of itself a bit smaller and higher up,
and two make the lowest leaves on each side, which are small ferns
too. Choosing a rule at random, over and over, and drawing each point
where it lands, the fern appears.

Each rule takes the point x y to

  x' = a × x + b × y + e
  y' = c × x + d × y + f

with its own six numbers, fractions like 0.85. The fern is 10 tall,
more than 4096ths can hold (up to 8), so this one is made half size:
halving e and f halves the whole fern, and then it fits. The table
holds a b c d e f for each rule, in 4096ths:

```forth
create rules
0 , 0 , 0 , 655 , 0 , 0 ,                \ the stem
3482 , 164 , -164 , 3482 , 0 , 3277 ,    \ the fern, smaller, higher
819 , -1065 , 942 , 901 , 0 , 3277 ,     \ the leaf on the left
-614 , 1147 , 1065 , 983 , 0 , 901 ,     \ the leaf on the right
variable rule  variable x  variable y
: k ( n -- v )  cells rule @ + @ ;
: step ( -- )
  x @ 0 k fx*  y @ 1 k fx* +  4 k +
  x @ 2 k fx*  y @ 3 k fx* +  5 k +  y ! x ! ;
```

Forth has no random numbers built in, but a few shifts and `XOR`s make
a good stream of them (a *xorshift* generator). `CHOOSE` turns one
into a number from 0 to n-1: `UM*` multiplies it by n, and the high
cell is the answer.
The stem is chosen 1 time in 100, the smaller fern 85, each leaf 7:

```forth
variable seed  1 seed !
: random ( -- u )
  seed @  dup 7 lshift xor  dup 9 rshift xor  dup 8 lshift xor  dup seed ! ;
: choose ( n -- 0..n-1 )  random um* nip ;
: pick-rule ( -- )
  100 choose  dup 1 < if drop 0 else  dup 86 < if drop 1 else
  93 < if 2 else 3 then then then
  6 * cells rules + rule ! ;
```

Drawing needs to know which part of the fern to show: the point in
the middle of the screen (`CX` and `CY`) and how many pixels make 1.0
(`ZOOM`). The fern is 5 tall now, so 48 pixels to 1.0 fits it on the
screen's 240:

```forth
variable cx  variable cy  variable zoom
: plot ( colour -- )
  x @ cx @ - zoom @ one */ 160 +
  cy @ y @ - zoom @ one */ 120 +
  over 320 u< over 240 u< and if rot setpixel else drop 2drop then ;
: fern ( n colour -- )
  1 seed !  0 x !  0 y !  swap 0 do pick-rule step dup plot loop drop ;
: whole ( -- )  512 cx !  10240 cy !  48 zoom ! ;
clean whole 20000 5 fern
```

<!-- picture: forth-fern -->

![A green fern, its leaves made of smaller leaves](img/forth-fern.png)

The `U<` in `PLOT` checks both "not below 0" and "not past the edge" at
once: a negative number, seen as unsigned, is huge. 20,000 points take
about 40 seconds.

### Zooming in

Zooming in is only a change to the view: a bigger `ZOOM`, and the
middle moved to the part to look at. The lowest leaf on the right
fills the screen at three times the size:

```forth
clean 2560 cx !  4080 cy !  144 zoom !  60000 13 fern
```

<!-- picture: forth-fern-zoom -->

![The fern's lowest right leaf, filling the screen: a small fern of its own](img/forth-fern-zoom.png)

The leaf is a small fern, with leaves of its own. Zoomed in, most
points land off the screen, so it takes more of them: three times as
many here, about two minutes, for about half as many dots on the
screen.

How far can it go? The points are kept in 4096ths, so no two are
closer than 1/4096. At `ZOOM` 4096, one 4096th is a whole pixel, and
beyond that the points line up on a grid, with gaps between. To go
further, a program needs smaller steps: 16384ths (with less room), or
doubles, with `M*` and the double words of chapter 8, slower but with
over two billion steps.

## Things to try

1. Make `.dec` and `FIX` work in thousandths (three places).
2. Change the ball's gravity to 8, and throw one with a speed of 0
   across: what does it do?
3. Add a minute hand that moves: draw the hand in XOR, wait with `MS`,
   draw it again and move it 6 degrees.
4. A sine without a table: Bhaskara, an Indian mathematician, found
   that for angles from 0 to 180, the sine of a is close to
   4a(180 − a) ÷ (40500 − a(180 − a)). Write a `SIN2` with `*/` (keep
   every number in between under 32768) and compare it with `SIN`.
5. Make a pyramid: five corners and eight edges, drawn with `VIEW`
   and `WIRE`.
6. Colour the fern by the rule that made each point, so you can see
   which parts come from which.
7. **The Mandelbrot set.** For each pixel, take a point c (cr across,
   ci up), start with z = 0 (zr = 0 and zi = 0), and repeat up to 15
   times: the new zr is zr × zr − zi × zi + cr, and the new zi is
   2 × zr × zi + ci. Stop when zr × zr + zi × zi reaches 4. Colour the
   pixel by how many times it went round. Try cr from -2.2 to 0.8 and
   ci from -1.25 to 1.25, in 4096ths, with `FX*`. Be careful: zr and
   zi can grow past 2 just before they stop, and squaring that
   overflows 4096ths, so check both are under 2 (8192) before
   squaring. Then zoom in on its edge, as with the fern. (X16 Logo's
   guide has it in Logo, in its chapter on pixels.)
