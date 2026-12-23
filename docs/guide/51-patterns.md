# 51. The built-in tracker

Chapter 50's tracker was Logo, so it stumbled whenever Logo was busy.
The X16 Logo has a tracker built in that plays in the interrupt, 60
times a second, whatever your program is doing: drawing, thinking,
loading a file or waiting for a key. It reads patterns written the way
chapter 50 wrote them.

## PATTERN

`pattern` gives a pattern a name and stores it, ready to play. It
takes the name and a list of tracks, each a voice and then its steps:

```logo
pattern "verse [[2 c5 - e5 - g5 - e5 - c5 - - - . . . .]
                [1 c3 - - - - - - - g2 - - - - - - -]]
```

The steps mean the same as before: a pitch starts a note, `-` holds
it, and `.` lets it go. Pitches are note names or hertz, as for
`note`. Then `playsong` plays a list of patterns, one after another:

```logo
setwave 1 "triangle
setvolume 2 40
playsong [verse verse]
```

`playsong` doesn't wait: the song plays in the background and the
prompt comes back at once. `songp` (or `song?`) says whether a song is
still playing, and `stopsong` stops it:

```logo
stopsong
playsong [verse]
print songp
wait 150
print songp
```

```text
true
false
```

`loopsong` is the same as `playsong`, but goes back to the start at
the end, over and over, until `stopsong`. QUIET and the STOP key stop a
song as well.

```logo
loopsong [verse]
cs repeat 360 [fd 1 rt 1]
repeat 20 [print reverse [a b c d e f g h]]
stopsong
```

This time the drawing and printing don't hold the music up at all.

## The rules for patterns

- **A track is a voice, 1 to 24, and then its steps.** PSG voices use
  their wave, volume and envelope; FM voices their instrument. Set
  those up first, with chapter 47 and 48's commands.
- **A pattern has up to 8 tracks,** and they must all have the same
  number of steps, from 1 to 255.
- **Up to 16 patterns can be stored.** A new `pattern` with the same
  name replaces the old one, even while it plays.
- **A step is a quarter of a beat,** so `c4 - - -` is a note one beat
  long, and 16 steps make a bar of four beats. That's how most step
  sequencers and drum machines count.

`pattern` checks the whole list before storing it, so a mistake is
caught straight away, not in the middle of the song:

```logo error
pattern "oops [[1 c4 - - -] [2 c4 -]]
```

```text
pattern doesn't like [2 c4 -] as input
```

The second track has two steps where the first has four.

## The tempo

`settempo` takes a number of beats a minute, from 20 to 300, and
every song starts at 120. Unlike chapter 50's tracker, any tempo
works, not only those that are whole numbers of sixtieths:

```logo
settempo 90
playsong [verse]
wait 60
settempo 160
```

The tempo can change while the song plays, and the change is heard
straight away.

## A whole song

Here's a short song with four tracks: a tune and a bass on the FM
chip, and drums on the PSG.

```logo
to song.setup
setinstrument 17 0
setinstrument 20 33
setvolume 20 52
setwave 3 "noise
setenvelope 3 [0 4 0 2]
setvolume 3 40
setwave 4 "triangle
setenvelope 4 [0 8 0 4]
pattern "a [[17 c4 - e4 - g4 - e4 - f4 - a4 - g4 - e4 -]
            [20 c2 - - - - - - - f1 - - - g1 - - -]
            [3  c7 . c7 . c7 . c7 . c7 . c7 . c7 . c7 .]
            [4  c2 . . . . . . . c2 . . . . . . .]]
pattern "b [[17 e4 - d4 - c4 - d4 - e4 - - - . . . .]
            [20 a1 - - - g1 - - - c2 - - - . . . .]
            [3  c7 . c7 . c7 . c7 . c7 . c7 . c7 . c7 .]
            [4  c2 . . . c2 . . . c2 . . . c2 . c2 .]]
settempo 100
end
```

```logo
song.setup
playsong [a a b]
```

## Louder and softer steps

A step can have a volume of its own: a list of a pitch and a volume,
from 0 to 63. 63 is the voice's own volume, the one `setvolume` set,
and smaller numbers are quieter than that. This hi-hat is softer on the
off-beats:

```logo
pattern "hats [[3 c7 . [c7 30] . c7 . [c7 30] . c7 . [c7 30] . c7 . [c7 30] .]]
playsong [hats hats]
```

A plain step plays at the voice's own volume, the same as `[c7 63]`.
Because the step's volume is a share of `setvolume`'s, one `setvolume`
still turns a whole track up or down, accents and all. Step volumes
work on FM voices too, which is how an FM drum track gets its swing.

A `-` after a step with a volume holds the note at that volume. A
volume can't go with `-` or `.`:

```logo error
pattern "wrong [[3 [- 40] c7]]
```

```text
pattern doesn't like [- 40] as input
```

## Notes held from one pattern to the next

When a pattern ends, the voices the next pattern doesn't use are let
go. But a voice the next pattern does use keeps its note, so a `-` at
the start of the next pattern holds it on, the way a tied note does in
written music:

```logo
pattern "up   [[17 c4 - - - e4 - - - g4 - - - c5 - - -]]
pattern "hold [[17 - - - - - - - - - - - - . . . .]]
playsong [up hold]
```

The high C rings on for another three beats. At the end of the song
every voice is let go.

## Space

The patterns share about 2 KB of memory. A plain step takes 2 bytes,
and every step of a pattern with any volumes in it takes 3, so that's
room for about five patterns of 64 steps with four tracks each, or a
lot of short ones. `pattern` says so if a new one doesn't fit. Shorter
patterns played several times are the way to fit a long song in.

## Things to try

- Turn chapter 50's `chorus` into a `pattern` and play
  `[verse verse chorus verse]`.
- Add a fifth track to `song.setup`'s patterns: a PSG snare on beats
  2 and 4.
- Make an FM drum kit from chapter 49's instruments, one voice each,
  and write a pattern for it with step volumes.
- Use a held note across patterns for a long chord at the end of a
  song.
- Find the fastest tempo at which the tune still sounds like a tune.
