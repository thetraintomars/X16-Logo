# 40. Changing colours without drawing

Chapter 6 showed that `setpalette` changes what a colour number looks
like. The screen remembers colour *numbers*, not colours, so changing
a colour changes everything already drawn in it, at once, without
drawing anything again. This chapter uses that for skies, moving water
and fades. The tricks are as old as home computers, because they make
things move on screen far faster than redrawing them could.

## Colours of your own

There are 256 colour numbers. The first 16 are the standard colours
from chapter 6, which the text and your earlier drawings use. The
rest are free to change, so this chapter uses numbers from 100 up.

`setpalette` takes a colour number and a list of red, green and blue,
each from 0 to 100. `palette` gives the mix back:

```logo
setpalette 100 [100 50 0]
show palette 100
```

```text
[100 53 0]
```

The 50 came back as 53, because the X16 has 16 levels of each colour
and 50 isn't one of them. The numbers have to be whole numbers.

## A sky in sixteen colours

A sunset sky fades from purple at the top to orange at the bottom.
`sunset` sets colours 100 to 115 to the steps in between, and `band`
fills a strip of the screen with one colour:

```logo
to sunset
for [i 0 15] [setpalette 100 + :i (list 100 - 3 * :i round 60 - 3.5 * :i 10 + 4 * :i)]
end

to band :y :c
setpc :c
penup setxy -160 :y pendown
filled :c [setxy 159 :y setxy 159 :y + 14 setxy -160 :y + 14 setxy -160 :y]
end
```

```logo
clearscreen hideturtle
sunset
for [i 0 15] [band -119 + 15 * :i 100 + :i]
```
<!-- picture: sunset -->

Colour 100 is at the bottom and 115 at the top. (The screen runs from
−119 at the bottom to 120 at the top, so the bands start at −119.)

Now the same picture at night. Nothing is drawn; only the sixteen
colours change:

```logo
to night
for [i 0 15] [setpalette 100 + :i (list 0 round :i / 3 10 + 2 * :i)]
end
```

```logo
night
```
<!-- picture: night -->

## Colour cycling

If each colour takes the mix of the one next to it, and the last
takes the first's, the colours appear to move along the picture. This
is called *colour cycling*:

```logo
to cycle :from :to
localmake "first palette :from
for [i :from :to - 1] [setpalette :i palette :i + 1]
setpalette :to :first
end
```

Here are sixteen rings, each in its own colour, shading from red in
the middle through to blue and back:

```logo
to rings
for [i 0 15] [
  setpalette 100 + :i (list abs 100 - 12 * :i 0 100 - abs 100 - 12 * :i)
  setpc 100 + :i
  penup setxy 0 -6 * (:i + 1) setheading 90 pendown
  repeat 72 [forward (:i + 1) * 6 * 0.0873 left 5]
]
end
```

```logo
clearscreen hideturtle
rings
```
<!-- picture: rings -->

Cycle the colours over and over, and the rings seem to flow outwards
from the middle:

```logo norun
repeat 200 [cycle 100 115 wait 3]
```

Each round changes sixteen colours, which is quick: the picture itself
is never touched, however big it is. (The pictures in this guide can't
move, so try this one on the X16.)

### Running in the background

With WHEN from chapter 11, the cycling carries on by itself while you
do other things:

```logo norun
when [every 3] [cycle 100 115]
```

`clearwhens` stops it. This is how games make water ripple and
lights flash while the game goes on.

## Water

A waterfall is a column of stripes in shades of blue. Cycling the
shades makes the water fall:

```logo
to waterfall
for [i 0 7] [setpalette 100 + :i (list 0 30 + 10 * :i 60 + 5 * :i)]
for [i 0 7] [setpalette 108 + :i palette 107 - :i]
for [y -119 120] [
  setpc 100 + remainder 120 - :y 16
  penup setxy -40 :y pendown setxy 40 :y
]
end
```

```logo
clearscreen hideturtle
waterfall
```
<!-- picture: waterfall -->

The second FOR copies the shades in reverse, so the sixteen colours go
dark, light, dark, and the stripes blend into each other. Each stripe
is one row of the screen, and row by row the colours count up from 100
to 115 and start again. Cycling them with `cycle 100 115` moves every
stripe down one row each time:

```logo norun
repeat 300 [cycle 100 115 wait 2]
```

## Fades

To fade a picture out, every colour on the screen gets darker step by
step until it's black. First keep the colours as they were, so they
can come back:

```logo
to keep.colours :from :to
output map [palette ?] iseq :from :to
end

to dim :from :saved :percent
foreach :saved [setpalette :from + # - 1 map [round ? * :percent / 100] ?]
end
```

`dim 100 :saved 50` sets the colours from 100 on to half their kept
brightness. A loop does the rest:

```logo
to fade.out :from :saved
for [p 100 0 -10] [dim :from :saved :p wait 2]
end

to fade.in :from :saved
for [p 0 100 10] [dim :from :saved :p wait 2]
end
```

```logo
clearscreen hideturtle
sunset
for [i 0 15] [band -119 + 15 * :i 100 + :i]
make "saved keep.colours 100 115
fade.out 100 :saved
```
<!-- picture: faded -->

The screen is black, but the drawing is still there:

```logo
fade.in 100 :saved
```
<!-- picture: unfaded -->

To fade everything, text and turtle included, keep and dim colours 0
to 255. That's slower: 256 colours each step instead of 16.

## Things to try

- Make a `dawn` to go with `sunset` and `night`, and change the sky
  from night to dawn to day, a step at a time.
- Draw chapter 10's spiral with each side in the next colour from 100
  to 115, then cycle the colours.
- Cycle only some of the waterfall's colours. What happens?
- Fade one colour to another instead of to black: work out each step
  between the two mixes.
