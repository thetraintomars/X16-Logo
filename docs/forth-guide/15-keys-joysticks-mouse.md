# Keys, joysticks and the mouse

A game needs to know what the player is doing, while it goes on
drawing. This chapter is about reading the keyboard a key at a time,
the X16's joysticks and game pads, and the mouse, and about putting
them together in a *game loop*.

## Waiting

`MS` ( n -- ) waits n milliseconds (thousandths of a second), so
`1000 MS` is one second. It is how a program sets its pace:

```forth
: slowly ( -- )  5 0 do i . 200 ms loop cr ;
slowly
```

```text
0 1 2 3 4
```

## Keys

`KEY` ( -- c ) waits for a key and gives its character code (chapter 8),
without showing it. `KEY?` ( -- flag ) says whether a key is waiting,
without waiting itself:

```forth
key? .
```

```text
0
```

Together they make a loop that does something until a key is pressed:

```forth
: until-key ( -- )  begin ." ." 100 ms key? until key drop cr ;
```

```forth norun
until-key
```

The `KEY DROP` at the end takes the waiting key, so it doesn't turn up
later. A loop that reacts to keys:

```forth
: steer ( -- )
  begin
    key case
      [char] a of ." left " endof
      [char] d of ." right " endof
      [char] q of cr exit endof
    endcase
  again ;
```

```forth norun
steer
```

## Joysticks and game pads

`JOYSTICK` ( n -- buttons ) reads game pad n (1 to 4; 0 is the keyboard
acting as one, with the cursor keys) and gives a number with one *bit*
for each button held down. Words name the bits: `JOY-UP JOY-DOWN
JOY-LEFT JOY-RIGHT`, `JOY-A JOY-B JOY-X JOY-Y`, `JOY-L JOY-R`,
`JOY-START JOY-SELECT`. `AND` picks one out (chapter 4):

```forth
joy-up . joy-left . joy-a .
```

```text
8 2 2048
```

```forth
: up? ( -- flag )  1 joystick joy-up and 0<> ;
up? .
```

```text
0
```

(No pad is plugged in here, so nothing is held.)

`JOYSTICK?` ( n -- flag ) says whether pad n is plugged in.

## The mouse

`MOUSEPOS` ( -- x y ) gives the pointer's place in the screen's pixels
(320 × 240 in `LORES`), `BUTTON?` ( -- flag ) whether a button is held,
and `BUTTON` ( -- n ) which one was pressed last (1 left, 2 right, 3
middle; 0 if none since it was last asked), with `CLICKPOS` ( -- x y )
where:

```forth
: paint ( -- )  lores  begin button? if mousepos 7 setpixel then key? until key drop ;
```

```forth norun
paint
```

## A game loop

A game does the same few things over and over, many times a second:
read the controls, move things, draw, wait a moment. Here is a dot
steered with a game pad (or the keyboard's cursor keys, as pad 0),
until START (or Return) is pressed:

```forth
variable x  variable y
: show ( colour -- )  x @ y @ rot setpixel ;
: nudge ( buttons -- )
  dup joy-left and if -1 x +! then
  dup joy-right and if 1 x +! then
  dup joy-up and if -1 y +! then
      joy-down and if 1 y +! then ;
: game ( -- )
  lores clean  160 x !  120 y !
  begin
    0 joystick
    dup nudge  7 show
    20 ms
    joy-start and
  until ;
```

```forth norun
game
```

Each time round: `0 JOYSTICK` reads the pad, `NUDGE` changes the place
for each direction held, `7 SHOW` draws the dot there (leaving a
trail, a drawing toy), and `20 MS` sets the pace, about 50 times a
second. `JOY-START AND` ends the loop when START is held. Keeping the
work in small words (`SHOW`, `NUDGE`) makes the loop itself easy to
read, and each part easy to try on its own. (Not `MOVE`: that is
Forth's own word for copying memory, chapter 7, and a new `MOVE` would
hide it.)

## Things to try

1. Make `SLOWLY` count down from 10, one a second.
2. Change `STEER` to move a turtle (chapter 13): `a` and `d` turn it,
   `w` moves it forward.
3. Rub the dot out in the game loop before moving it (`0 SHOW`), so
   it moves instead of drawing.
4. Make the mouse's left button draw in white and the right in red.
