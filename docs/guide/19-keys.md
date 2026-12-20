# 19. Keys and the mouse

`readword` and `readlist` wait for a whole line and the Return key.
Games and drawing programs need to react to single keys as soon as
they're pressed, and to the mouse.

## One key at a time

`readchar` (`rc`) waits for one key and gives it back, without waiting
for Return and without showing it on the screen. This drawing program
reads keys one after another and moves the turtle for each:

```logo
to quickdraw
make "key readchar
case :key [
  [[f] fd 10]
  [[b] bk 10]
  [[l] lt 15]
  [[r] rt 15]
  [[u] pu]
  [[d] pd]
  [[c] cs]
]
if not equalp :key "q [quickdraw]
end
```

```logo
cs
quickdraw
```
<!-- input: ffffrrrrrrffffrrrrrrffffrrrrrrrrrrllllffffffffrrrrrrrrffffffffq -->
<!-- picture: quickdraw -->

![a square and a slanting line, drawn one key at a time](img/quickdraw.png)

| Key | Does |
|---|---|
| f, b | forward, back 10 |
| l, r | turn left, right 15 degrees |
| u, d | pen up, pen down |
| c | clear the screen |
| q | quit |

Each time round, `quickdraw` reads a key, does what it means, and uses
itself again unless the key was `q`. Keys it doesn't know are ignored,
because `case` has no clause for them.

The arrow keys work too: `readchar` gives a special character for each,
and `ascii` turns a character into its number. Up is 145, down 17, left
157 and right 29:

```logo norun
print ascii readchar
```

## Not waiting: KEYP

`readchar` waits until a key is pressed, so the program stops while it
waits. In a game, things have to keep moving. `keyp` is true if a key
has been pressed and is waiting to be read, so a program can check
without stopping:

```logo
to drive
fd 2
if keyp [steer readchar]
drive
end

to steer :key
if equalp :key "l [lt 30]
if equalp :key "r [rt 30]
end
```

```logo norun
cs
drive
```

The turtle keeps moving, and turns when you press l or r. Press Ctrl+C
to stop it.

## Keys while turtles move: WHEN [key]

Chapter 11's turtles move by themselves. `when [key]` runs instructions
each time a key is pressed, while the turtles carry on:

```logo norun
cs
setspeed 40
when [key] [steer readchar]
```

Now the turtle is driven by the keys, and your program is free to do
other things. This is how the games in part 7 read the keyboard.

## The mouse

`mousepos` gives the mouse pointer's position, as a list of x and y in
turtle steps, the same as `pos`. The pointer appears when you first use
it. `buttonp` is true while a mouse button is held down.

This program makes the turtle follow the mouse, drawing when the button
is held:

```logo
to follow
ifelse buttonp [pd] [pu]
setpos mousepos
follow
end
```

```logo norun
cs
follow
```

Press Ctrl+C to stop following.

`when [click]` runs instructions each time the button is clicked, and
`clickpos` says where the click was. This draws a line to each place
you click, like joining the dots:

```logo norun
cs
when [click] [setpos clickpos]
```

`clearwhens` (or Ctrl+C) stops it.

## Things to try

- Add keys to `quickdraw` for colours: `1` to `9` set the pen colour.
- Add an `s` key that draws a square where the turtle is.
- Change `drive` so the arrow keys steer instead of l and r.
- Make `follow` change the pen colour each time the button is pressed.
- Combine `when [click]` with `filled` from chapter 6: click three
  corners, and a filled triangle appears.
