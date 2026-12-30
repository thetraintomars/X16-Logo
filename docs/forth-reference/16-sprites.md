# 16. Sprites

X16 Forth's own. A sprite shows an *image* anywhere on the screen,
over the picture, without drawing into it. Sprites are numbered 1 to
127 (0 is the mouse pointer; 1 is the turtle's once a turtle word has
run). A place is the sprite's top left pixel.

## Images

### `SPRITE-LOAD`
`SPRITE-LOAD ( addr u -- image )`
Copies an image from memory into video memory and gives its number.
An image is its pixels row by row, a byte each (a colour, 0
see-through): 256 bytes for 16 by 16. There is room for 16 KB.

### `SPRITE-RESET`
`SPRITE-RESET ( -- )`
Hides every sprite but the turtle's, stops them, and gives the images'
room back.

## Showing

### `SPRITE`
`SPRITE ( image w h n -- )`
Makes sprite n show an image w by h pixels (8, 16, 32 or 64 each), in
256 colours, in front of the picture, where the sprite was.

```forth
create dot 64 allot  dot 64 7 fill
lores clean
dot 64 sprite-load constant dot-image
dot-image 8 8 2 sprite
100 50 2 sprite-at  2 sprite-pos . .
```
```text
50 100
```

### `SPRITE-AT` `SPRITE-POS`
`SPRITE-AT ( x y n -- )` · `SPRITE-POS ( n -- x y )`
Put a sprite at a place; say where it is.

### `SPRITE-SHOW` `SPRITE-HIDE`
`SPRITE-SHOW ( n -- )` · `SPRITE-HIDE ( n -- )`
Show it; hide it.

### `SPRITE-IMAGE` `SPRITE-SIZE` `SPRITE-BPP`
`SPRITE-IMAGE ( image n -- )` · `SPRITE-SIZE ( w h n -- )` · `SPRITE-BPP ( 4|8 n -- )`
Change one thing: its image, its size, or its colours (8 bits a pixel,
256 colours; 4 bits, 16).

### `SPRITE-FLIP` `SPRITE-DEPTH` `SPRITE-PALETTE`
`SPRITE-FLIP ( 0-3 n -- )` · `SPRITE-DEPTH ( 0-3 n -- )` · `SPRITE-PALETTE ( 0-15 n -- )`
Turn its image round (1 left to right, 2 upside down, 3 both); how far
in front it is (0 hidden, 1 behind the picture, 3 in front of
everything); which 16 colours a 4-bit image uses.

## Meeting

### `SPRITE-HIT` `SPRITE-OVERLAP?`
`SPRITE-HIT ( n -- m )` · `SPRITE-OVERLAP? ( a b -- flag )`
The first sprite whose box overlaps sprite n's, or 0; do two overlap?

```forth
dot-image 8 8 3 sprite  104 54 3 sprite-at
2 3 sprite-overlap? .  2 sprite-hit .
```
```text
-1 3
```

### `SPRITE-MASK` `SPRITE-HITS`
`SPRITE-MASK ( 0-15 n -- )` · `SPRITE-HITS ( -- mask )`
The video chip's own collisions: give sprites masks; SPRITE-HITS is
the masks whose pixels have touched since it was last asked.

## Moving by themselves

Sprites 1 to 32 can move by themselves, 60 times a second.

### `SPRITE-VELOCITY` `SPRITE-VELOCITY@`
`SPRITE-VELOCITY ( vx vy n -- )` · `SPRITE-VELOCITY@ ( n -- vx vy )`
Pixels a second to the right and down (negative for left and up); 0 0
stops it.

### `SPRITE-WRAP` `SPRITE-BOUNCE` `SPRITE-FENCE` `SPRITE-WINDOW`
`SPRITE-WRAP ( -- )` · `SPRITE-BOUNCE ( -- )` · `SPRITE-FENCE ( -- )` · `SPRITE-WINDOW ( -- )`
What every moving sprite does at the screen's edge: come back on the
other side (to start with); bounce off; stop, still on the screen; go
on, out of sight.

### `SPRITE-STOPPED?` `SPRITE-BOUNCED?`
`SPRITE-STOPPED? ( n -- flag )` · `SPRITE-BOUNCED? ( n -- flag )`
Did a fence stop it; has it bounced since last asked?
