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
still playing, and `stopsong` stops it. `soundp` is `true` while a
song plays too, as it is for any other sound:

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

## The drum kit

Drums get a track of their own, with `kit` where the voice number
would be, and the drums' names as its steps:

```logo
settempo 110
pattern "rock [[kit [kick hat] . hat . [snare hat] . hat .
                    [kick hat] . [kick hat] . [snare hat] . hat .]]
playsong [rock rock]
```

A step in a kit track is one of these:

| Step | Means |
|---|---|
| `kick` | that drum |
| `[kick hat]` | several drums at once |
| `[snare 30]` or `[kick hat 30]` | with a volume, as for other steps |
| `.` or `-` | no drum |

A drum doesn't need a hold: it rings on by itself, so `.` and `-`
mean the same in a kit track. These are the names:

| Name | Drum | | Name | Drum |
|---|---|---|---|---|
| `kick` | bass drum | | `tom1` to `tom6` | toms, high to low |
| `snare` | snare drum | | `cowbell` | cowbell |
| `rim` | rim shot | | `tambourine` | tambourine |
| `clap` | hand clap | | `shaker` | shaker |
| `hat` | closed hi-hat | | `bongo` | bongo |
| `pedalhat` | pedal hi-hat | | `conga` | conga |
| `openhat` | open hi-hat | | `woodblock` | wood block |
| `crash` | crash cymbal | | `claves` | claves |
| `ride` | ride cymbal | | `triangle` | triangle |
| `splash` | splash cymbal | | | |

Every other drum the X16 knows has a number, the one electronic drum
machines use for it, from 25 to 87, and a name made from it: `drum57`
is the second crash cymbal, `drum69` a cabasa. The sound appendix of
the *Commander X16 Programmer's Reference Guide* lists them all.

### Where the drums play

You don't choose voices for a kit. Its drums are the FM chip's own,
and they play on the FM voices 17 to 22 that the song's other tracks
leave free. Each drum is loaded onto one of them the first time it's
hit and then stays there, so a kit of up to six drums never has to be
loaded again. A bigger kit still works: drums take turns on the free
voices. Up to 10 different drums can be used in all the patterns
together.

```logo
pattern "band [[17 c4 - e4 - g4 - e4 - c4 - e4 - g4 - e4 -]
               [kit kick . hat . snare . hat . kick . kick . snare . openhat .]]
playsong [band]
```

Here the tune has voice 17, so the kit's four drums share 18 to 22.
If every voice from 17 to 22 has a track of its own, the FM drums have
nowhere to play, and the kit is silent: give its drums PSG voices
instead, as below.

Several drums in a step each count as a track, out of the 8 a pattern
can have: `[kick hat]` in a kit with a tune and a bass makes four.

### Your own drum sounds: SETDRUM

`setdrum` gives a drum a voice of its own, at a pitch you choose, so a
kit can use chapter 49's PSG drums, or an FM instrument you prefer.
The drum then plays as a song's note on that voice, with its wave and
envelope:

```logo
setwave 1 "noise
setenvelope 1 [0 3 0 2]
setdrum "hat 1 "c7
playsong [rock]
```

The hi-hat is now the PSG's hiss on voice 1, and the kick and snare
are still the FM chip's. `setdrum` with just the drum, in brackets,
gives it back:

```logo
(setdrum "hat)
```

### Muting the drums

`mute "kit` silences the whole kit, and `unmute "kit` brings it back,
the same as for any other track.

```logo
loopsong [band]
mute "kit
wait 120
unmute "kit
wait 120
stopsong
```

### A whole beat

[examples/kitdemo.lg](../../examples/kitdemo.lg) puts it together: a
rock beat with an FM bass, softer hi-hats between the beats, an open
hi-hat at the end of the bar, a crash to start, and a fill on the toms
and snare every fourth bar. Load it and type `demo`; `fade 120` ends it
gently.

## Space

The patterns share about 2 KB of memory. A plain step takes 2 bytes,
and every step of a pattern with any volumes in it takes 3, so that's
room for about five patterns of 64 steps with four tracks each, or a
lot of short ones. `pattern` says so if a new one doesn't fit. Shorter
patterns played several times are the way to fit a long song in.

Patterns stay in memory until they're replaced or erased: stopping a
song doesn't free them, and nor does loading another file. So the
patterns of one program can leave no room for the next one's. To free
the room, erase them:

```logo
erasepattern "rock
erasepatterns
```

`erasepattern` takes one pattern's name, and `erasepatterns` erases
them all. A song that's playing stops first. A program with songs can
start with `erasepatterns`, so it has all the room whatever ran
before; the three music examples in chapter 54 do.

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
- Give `rock` a fill: a pattern with `tom1 tom1 tom3 tom3` where the
  last beat's hi-hats were, and play `[rock rock rock fill]`.
- Make the kit's hi-hat a PSG one with `setdrum`, and try different
  envelopes until it sounds right next to the FM kick and snare.
- Play a drum that has no name, such as `drum83` (a jingle bell)
  or `drum85` (castanets), and give it a place in a beat.
