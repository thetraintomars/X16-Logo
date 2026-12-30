# 15. Joysticks and the mouse

X16 Forth's own. KEY and KEY? (group 10) read the keyboard.

## Joysticks

### `JOYSTICK`
`JOYSTICK ( n -- buttons )`
Game pad n (1 to 4; 0 is the keyboard's, the arrow keys and others):
one bit for each button held. 0 if there is no such pad.

```forth
: up? ( -- flag )  1 joystick joy-up and 0<> ;
```

### `JOYSTICK?`
`JOYSTICK? ( n -- flag )`
Is game pad n there?

### `JOY-UP` `JOY-DOWN` `JOY-LEFT` `JOY-RIGHT` `JOY-A` `JOY-B` `JOY-X` `JOY-Y` `JOY-L` `JOY-R` `JOY-START` `JOY-SELECT`
`JOY-RIGHT ( -- 1 )` · `JOY-LEFT ( -- 2 )` · `JOY-DOWN ( -- 4 )` · `JOY-UP ( -- 8 )`
The buttons' bits, for AND with JOYSTICK's number: right 1, left 2,
down 4, up 8, start 16, select 32, Y 64, B 128, R 256, L 512, X 1024,
A 2048.

```forth
joy-up . joy-a .
```
```text
8 2048
```

## The mouse

The first mouse word shows the pointer; places are the screen's
pixels (320 by 240 in LORES, 640 by 480 in HIRES and the text screen).

### `MOUSEPOS`
`MOUSEPOS ( -- x y )`
Where the pointer is.

### `BUTTON?`
`BUTTON? ( -- flag )`
Is a button held down?

### `BUTTON` `CLICKPOS`
`BUTTON ( -- n )` · `CLICKPOS ( -- x y )`
The last click's button (1 left, 2 right, 3 middle; 0 if none since
the last BUTTON), and where it was.

```forth norun
: paint ( -- )
  lores begin  button? if mousepos 7 setpixel then  key? until
  key drop ;
```
