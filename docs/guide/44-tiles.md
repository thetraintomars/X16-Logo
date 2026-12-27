# 44. Tiles

Many old computer games are built from *tiles*: small square pictures
laid out in a grid, like a mosaic. A brick, a patch of grass and a
coin, repeated, make a whole level. The X16 can show 32 tiles of your
own design, each 8 by 8 pixels, in a grid of 40 across and 25 down
over the drawing. This chapter designs tiles, lays out a level from a
list of words, and has turtles find out what tile they're on.

## Designing a tile

`deftile` takes a tile number from 1 to 32 and eight rows. Each row
is a word of eight characters, where `X` is a dot of colour and `.` is
empty:

```logo
deftile 1 [XXXXXXX. XXXXXXX. XXXXXXX. ........ XXX.XXXX XXX.XXXX XXX.XXXX ........]
```

That's a brick. A row can also be a number from 0 to 255, one bit per
dot (128 is the left dot), which is how tiles were written in old
magazines: `deftile 2 [255 129 129 129 129 129 129 255]` is a square
outline.

Numbers can be written in hex after a `$`, or in binary after a `%`,
as X16 BASIC writes them (chapter 36 has more on both). The same square outline is
`[$FF $81 $81 $81 $81 $81 $81 $FF]` in hex, and in binary, where
each 1 is a dot, it looks like the picture:

```logo norun
deftile 2 [%11111111 %10000001 %10000001 %10000001 %10000001 %10000001 %10000001 %11111111]
```

The `%` matters. Without it, `11111111` is an ordinary number in the
millions, far too big for a row, so `deftile` complains and suggests
adding the `%`.

## Putting tiles on the screen

`settile` puts a tile in a cell of the grid. Columns go from 0 to 39
across and rows from 0 to 24 down, from the top left, so each cell
covers 8 by 8 pixels of the screen:

```logo
clearscreen hideturtle
settile [5 3] 1
(settile [6 3] 1 8 2)
(settile [7 3] 1 2 0)
show tile [6 3]
show tile [8 3]
```

```text
1
0
```

On its own, a tile is white with a see-through background. With round
brackets, `settile` takes two more inputs: the colour of the dots and
the colour of the background, from 0 to 15, where 0 means see-through.
The second brick is orange on red; the third is red on see-through.

`tile` says which tile is in a cell, 0 for none. `(settile [6 3] 0)`
would empty the cell, and `cleartiles` empties them all.

Tiles sit *over* the drawing, the turtle's lines and the turtles
themselves, and drawing never disturbs them. `clearscreen` doesn't
remove them either; only `cleartiles` does.

## A level from words

Laying out a level cell by cell would take hundreds of `settile`s.
Instead, write the level as a list of words, one word per row, with a
letter for each tile, and let a procedure lay it out. First, some
tiles:

```logo
to make.tiles
deftile 1 [XXXXXXX. XXXXXXX. XXXXXXX. ........ XXX.XXXX XXX.XXXX XXX.XXXX ........]
deftile 2 [........ ........ ...X.... ...X..X. X..X.X.. .X.XX..X ..XX.XX. XXXXXXXX]
deftile 3 [........ .XX..... X..X..XX .....XX. ........ ..XX.... XX..X..X ......X.]
deftile 4 [..XXXX.. .XXXXXX. XX.XX.XX XX.XX.XX XX.XX.XX XX.XX.XX .XXXXXX. ..XXXX..]
end
```

Tile 1 is a brick, 2 grass, 3 water and 4 a coin. `put.letter` lays
one letter's tile in its colours, and `lay.level` goes through every
letter of every row:

```logo
to put.letter :letter :col :row
case :letter [
  [[B] (settile list :col :row 1 8 2)]
  [[G] (settile list :col :row 2 5 0)]
  [[W] (settile list :col :row 3 14 6)]
  [[C] (settile list :col :row 4 7 0)]
]
end

to lay.level :rows
cleartiles
foreach :rows [
  localmake "row # - 1
  foreach ? [put.letter ? # - 1 :row]
]
end
```

The outer FOREACH's `#` is the row number, kept in `row` because the
inner FOREACH has a `#` of its own: the column.

```logo
make "level [
  BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB
  B......................................B
  B..C.......C..........C..........C.....B
  B......BBBBBBBB............BBBBBB......B
  B......................................B
  B...C..........BBBBBBBBB...........C...B
  B.................C....................B
  B..BBBBB.....................BBBBB.....B
  B..........C.........C.................B
  B......................................B
  BGGGGGGGGGGGGGWWWWWWWWWWWGGGGGGGGGGGGGGB
  BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB
]
```

```logo
clearscreen hideturtle
make.tiles
lay.level :level
```
<!-- picture: tile-level -->

Changing the level is just changing the words. The dots are cells
with no tile; `put.letter` does nothing for them.

## Which tile is the turtle on?

Turtle positions and grid cells are counted differently: the turtle
from the middle of the screen, upwards, in pixels; the grid from the
top left, downwards, in cells of 8. `cell.of` turns a position into a
cell:

```logo
to cell.of :p
output list int ((first :p) + 160) / 8 int (120 - last :p) / 8
end
```

```logo
show cell.of [0 0]
show cell.of [-156 116]
```

```text
[20 15]
[0 0]
```

`tile cell.of pos` is then the tile under the turtle. A turtle can
also look *ahead* before it moves, to see if there's a wall:

```logo
to ahead :steps
output tile cell.of list xcor + :steps * sin heading ycor + :steps * cos heading
end

to wander :moves
repeat :moves [
  if 1 = ahead 6 [right 90 + random 180]
  if 1 <> ahead 6 [forward 3]
]
end
```

`wander` walks the turtle around without ever going into a brick:
whenever there's a brick 6 steps ahead, it turns a random amount and
tries again.

```logo
penup setxy 0 60 setheading 40 pendown setpc 7
rerandom
wander 600
```
<!-- picture: tile-wander -->

The yellow trail bounces around the level like a ball, never into
a wall.

## Collecting coins

`when [ontile 1 4]` runs its instructions whenever turtle 1 is on a
cell holding tile 4. Here the instructions remove the coin and count
it:

```logo norun
make "coins 0
when [ontile 1 4] [
  settile cell.of pos 0
  make "coins :coins + 1
  (print [Coins:] :coins)
]
```

With that in place, a turtle steered with the keys (chapter 19), or
moving by itself (chapter 11), collects every coin it touches.
`clearwhens` stops the watching.

## Things to try

- Design a ladder tile and a door tile, and add letters for them to
  `put.letter`.
- Make the water dangerous: `when [ontile 1 3]` sends the turtle back
  to where it started.
- Write `count.coins :rows`, which counts the C's in the level's words
  (chapter 33's FILTER can help). Then print a message when the player
  has them all.
- Make `wander` try turning right first and left second instead of
  randomly. What path does the turtle follow?
