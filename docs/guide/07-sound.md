# 7. Sound and music

The X16 has two sound chips. One makes simple beeps, the other can
sound like a piano, a trumpet, a guitar and over 150 other instruments.
Logo can use both. Turn your speakers up and try:

```logo
tone 440 30
```

## Beeps with TONE

`tone` plays a beep. It takes two inputs:

1. The **pitch**: how high the note is, in vibrations per second
   (hertz). Bigger numbers are higher notes. People can hear from about
   20 up to 15,000 or more.
2. How long it lasts, in **sixtieths of a second**: 60 is one second,
   30 is half a second.

```logo
tone 220 30
tone 440 30
tone 880 30
```

Each note is twice the pitch of the one before, and sounds like the
same note, only higher. Musicians call that an **octave**.

Logo waits until each note ends before doing the next thing, so a
`repeat` makes a tune. This sounds like a siren, with the pitch going
up each time round:

```logo
repeat 30 [tone 300 + repcount * 20 2]
```

And this sounds like a robot, with a random pitch each time:

```logo
repeat 20 [tone 200 + random 800 5]
```

## Notes

These are the pitches of the white notes on a piano, starting from the
C in the middle of the keyboard:

| Note | C | D | E | F | G | A | B | C |
|---|---|---|---|---|---|---|---|---|
| Pitch | 262 | 294 | 330 | 349 | 392 | 440 | 494 | 523 |

Playing them one after another is a scale:

```logo
tone 262 15 tone 294 15 tone 330 15 tone 349 15
tone 392 15 tone 440 15 tone 494 15 tone 523 30
```

Remembering the numbers is hard, so let's give the notes names. Each of
these procedures plays one note for a quarter of a second:

```logo
to c
tone 262 15
end

to d
tone 294 15
end

to e
tone 330 15
end

to f
tone 349 15
end

to g
tone 392 15
end

to a
tone 440 15
end
```

Now a tune is easy to write. This is the start of *Twinkle, Twinkle,
Little Star*:

```logo
c c g g a a g wait 15
f f e e d d c
```

`wait 15` waits a quarter of a second, the same length as a note: a
**rest**, as musicians call it. Like `tone`, `wait` counts in
sixtieths of a second.

A tune can be a procedure too:

```logo
to twinkle
c c g g a a g wait 15
f f e e d d c wait 15
g g f f e e d wait 15
g g f f e e d wait 15
c c g g a a g wait 15
f f e e d d c
end
```

## Sound with pictures

A procedure can draw and play. This one beeps at every corner of a
shape, higher for shapes with more sides:

```logo
to singing.poly :sides
repeat :sides [fd 50 rt 360 / :sides tone 100 * :sides 10]
end
```

```logo
cs
singing.poly 3
singing.poly 5
singing.poly 8
```

## Music in the background: BGTONE

`tone` makes Logo wait until the note ends, so the turtle stops while
the music plays. `bgtone` (background tone) takes the same inputs, but
lines the note up and carries on at once. The X16 plays the notes in
the background while your program keeps going:

```logo
cs
repeat 8 [bgtone 262 + repcount * 40 15]
repeat 36 [fd 10 rt 10]
```

The circle is drawn while the notes play. Up to 15 notes can wait in
line; a pitch of 0 is a rest. `quiet` stops the background music and
throws away the notes that are waiting. `soundp` says whether
background music is still playing:

```logo
print soundp
```

## Real instruments: PLAY

The X16's other sound chip, called the **FM chip**, can imitate real
instruments. `play` gives it a whole tune at once, written with letters
for the notes:

```logo
instrument 0
play [c d e f g a b >c]
```

`instrument 0` chooses a piano, and `>c` means the C an octave higher.
Here's the same start of *Twinkle, Twinkle* as before, now on a
glockenspiel:

```logo
instrument 9
play [c c g g a a g2 f f e e d d c2]
```

The letters and numbers mean:

| Write | Means |
|---|---|
| `c d e f g a b` | a note |
| `c+` or `c-` | C sharp (a little higher) or C flat (a little lower) |
| `c2` | a C lasting a half note (`1` whole, `2` half, `4` quarter, `8` eighth, `16` sixteenth) |
| `c4.` | a dotted note: half as long again |
| `r` | a rest (`r2`, `r8`... for other lengths) |
| `l8` | from now on, notes are eighths unless they say otherwise |
| `o4` | octave 4, the middle of the keyboard (0 to 7) |
| `>` and `<` | up or down an octave |
| `t120` | tempo: 120 quarter notes a minute. Bigger is faster |

Use `+` for a sharp, not `#`: the X16 skips anything it doesn't
understand, so `c#` plays a plain C.

The tune can be split into several lists for different parts of the
song. Here's *Frère Jacques* on a flute, as a procedure:

```logo
to jacques
instrument 73
play [t100 o4 l4 c d e c c d e c]
play [e f g2 e f g2]
play [l8 g a g f l4 e c l8 g a g f l4 e c]
play [c <g >c2 c <g >c2]
end
```

```logo
jacques
```

## Choosing an instrument

`instrument` takes a number from 0 to 162. Here are some to start with:

| Number | Instrument | | Number | Instrument |
|---|---|---|---|---|
| 0 | piano | | 56 | trumpet |
| 9 | glockenspiel | | 57 | trombone |
| 11 | vibraphone | | 65 | saxophone |
| 13 | xylophone | | 71 | clarinet |
| 19 | church organ | | 73 | flute |
| 21 | accordion | | 105 | banjo |
| 24 | guitar | | 114 | steel drum |
| 33 | bass guitar | | 123 | bird tweet |
| 40 | violin | | 125 | helicopter |
| 46 | harp | | 127 | gunshot |

Numbers 0 to 127 follow the same order as the General MIDI list that
electronic keyboards use, so a list of General MIDI instruments shows
them all. Numbers 128 to 162 are mostly drums and sound effects. The
*Commander X16 Programmer's Reference Guide* lists every one.

This tries a tune on each of the first 20 instruments:

```logo
repeat 20 [print repcount - 1 instrument repcount - 1 play [l16 c e g >c]]
```

## Music in the background

`play` waits until the tune has finished. `bgplay` reads the same letters
and numbers but hands the tune over and carries on straight away, so the
turtle can draw while the music plays:

```logo
instrument 11
bgplay [t100 o4 l4 c c g g a a g2 f f e e d d c2]
repeat 36 [repeat 4 [fd 60 rt 90] rt 10]
```

`soundp` says `true` while there's music still to come, and `quiet`
stops it, the same as for `bgtone`. Tempo, octave and length carry on
from one `bgplay` to the next, so a long tune can be split over several.

## Things to try

- Finish *Twinkle, Twinkle* with `play` and an instrument you like.
- Write procedures for the black notes too, and play a scale that uses
  them. (C sharp is about 277.)
- Make a siren that goes up and then down again.
- Draw a picture that plays a note each time a part of it is finished.
- Make a doorbell: two notes, high then low, on the vibraphone.
- Use `bgtone` to play a tune while a spiral is drawn.
- Play *Frère Jacques* with `bgplay` while the turtle draws a row of
  houses.

Part 6 of this guide goes much further: voices you shape yourself,
chords, drums, and whole songs that play in the background
([chapter 47](47-sound-parts.md) onwards).
