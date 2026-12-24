# 48. Several voices

One voice plays one note at a time. Music usually has more going on: a
chord, a tune over a bass line, a drum keeping time. This chapter
plays voices together, adds the FM chip's instruments as voices of
their own, and makes them wobble.

## Chords

A **chord** is several notes at once. Each note needs a voice, and
because `note` doesn't wait, notes started one after another sound
together:

```logo
note 1 "c4 60
note 2 "e4 60
note 3 "g4 60
```

That's a C major chord. A procedure can play any chord, taking the
first voice and a list of notes, and giving each note the next voice
along:

```logo
to chord :voice :notes :length
foreach :notes [note :voice + # - 1 ? :length]
end
```

`#` is the position of the note in the list (chapter 29), so the
first note goes on `:voice`, the second on the one after, and so on.
Here are four chords that many songs are built on:

```logo
to four.chords
chord 1 [c4 e4 g4] 50 wait 60
chord 1 [g3 b3 d4] 50 wait 60
chord 1 [a3 c4 e4] 50 wait 60
chord 1 [f3 a3 c4] 50 wait 60
end
```

```logo
setenvelope 1 [0 30 25 20]
setenvelope 2 [0 30 25 20]
setenvelope 3 [0 30 25 20]
four.chords
```

Each voice keeps its own settings, so all three need the envelope.

## A tune over a bass line

A bass note can last while several notes of a tune play over it. The
long note goes first, then the tune with waits between its notes:

```logo
to tune :voice :notes :length
foreach :notes [note :voice ? :length wait :length]
end

to bar :bass :notes
note 1 :bass 60
tune 2 :notes 15
end
```

```logo
setwave 1 "triangle
setwave 2 "square
setvolume 2 40
bar "c3 [c5 e5 g5 e5]
bar "g2 [d5 g5 b5 g5]
```

This works while the tune's notes are all the same length and the bass
changes once a bar. Anything trickier, such as a bass that moves while
the tune holds a note, means keeping track of several voices at once.
Chapter 50 does that with WHEN, and chapter 51 hands the whole job
over to the X16.

## The FM voices

Voices 17 to 24 are the FM chip's. Each plays an **instrument**, from
the same list of 163 that chapter 7's `instrument` chooses from.
`setinstrument` gives one voice an instrument:

```logo
setinstrument 17 24
note 17 "e3 60
```

That's instrument 24, a guitar. Every FM voice starts with an
instrument of its own, so a chord on them sounds like a small band
straight away:

| Voice | Starts as | | Voice | Starts as |
|---|---|---|---|---|
| 17 | piano | | 20 | fretless bass |
| 18 | electric piano | | 21 | violin |
| 19 | vibraphone | | 22 | trumpet |

Voices 23 and 24 belong to BGPLAY and PLAY, as chapter 47 said.

`note`, `noteon`, `noteoff`, `setvolume`, `setpan` and `voicep` work
on FM voices the way they do on the PSG's, so `chord` and `tune` work
too:

```logo
setinstrument 17 0
setinstrument 18 0
setinstrument 19 0
chord 17 [c4 e4 g4] 60
```

What FM voices don't have is `setwave`, `setpulse` or `setenvelope`.
Each instrument already has its own sound and envelope: a piano dies
away and a flute doesn't, whatever you ask. Using one of those three
on an FM voice is a mistake:

```logo error
setwave 17 "saw
```

```text
setwave doesn't like 17 as input
```

An FM note can be from `"c+0` to `"c8`, or 18 to 4186 hertz. Notes in
hertz between two of the keyboard's notes are tuned to the nearest
sixty-fourth of a semitone, so slides and sirens work too.

## Both chips at once

The two chips play together, so a song can use both: the FM chip's
instruments for the tune and bass, the PSG for drums (chapter 49) or a
buzzy counter-melody. Here the bass is FM, and the tune is the PSG's
square wave:

```logo
setinstrument 20 33
setvolume 2 30
to bar2 :bass :notes
note 20 :bass 55
tune 2 :notes 15
end
```

```logo
bar2 "c2 [c5 e5 g5 e5]
bar2 "a1 [c5 e5 a5 e5]
bar2 "f1 [c5 f5 a5 f5]
bar2 "g1 [b4 d5 g5 d5]
setvolume 2 63
```

## Wobble: vibrato and tremolo

A singer or a violinist often lets a held note waver a little, which
makes it sound alive. A small wobble in pitch is called **vibrato**,
and a wobble in volume is **tremolo**. The FM chip can do both by
itself, with no work from Logo, using a part of the chip called the
LFO, the low frequency oscillator.

There's one LFO, shared by every FM voice. `setwobble` sets how many
times a second it wobbles, from 0 to 52. Then `setvibrato` and
`settremolo` say how much each voice wobbles: vibrato from 0 (none) to
7, and tremolo from 0 to 3.

```logo
setinstrument 17 40
setwobble 6
setvibrato 17 3
noteon 17 "a4
wait 120
noteoff 17
```

That's a violin with a gentle vibrato. Around 5 to 7 wobbles a second
sounds natural. Bigger vibrato numbers are wider: about a twentieth of
a semitone at 1, a semitone each way at 5, and seven semitones at 7,
which sounds more like a siren than a violin.

```logo
settremolo 17 2
noteon 17 "a4
wait 120
noteoff 17
settremolo 17 0
setvibrato 17 0
```

The LFO can wobble in four shapes. `setwobble` takes the shape as a
second input, in brackets:

| Shape | Sounds like |
|---|---|
| `"triangle` | an even waver, where the LFO starts |
| `"saw` | a pitch that climbs, then drops back, over and over |
| `"square` | two pitches taking turns, a trill |
| `"random` | a jittery, robotic warble |

```logo
(setwobble 8 "square)
setvibrato 17 4
note 17 "e4 90 wait 100
setvibrato 17 0
(setwobble 6 "triangle)
```

The last line puts the LFO back as it was. Plain `setwobble 6` would
change only the speed: the shape stays whatever it was last set to.

Because the LFO is shared, changing its speed or shape changes it for
every FM voice that wobbles. Each voice has its own amount, though,
and a voice with 0 doesn't wobble at all, whatever the LFO is doing.
The PSG has no LFO, so voices 1 to 16 can't wobble:

```logo error
setvibrato 1 3
```

```text
setvibrato doesn't like 1 as input
```

A voice keeps its wobble when it changes instrument.

### Settings that stay

Every voice keeps its settings until something changes them: its
instrument or wave, volume, pan, envelope, vibrato and tremolo, and the
LFO's speed and shape. `load` doesn't reset them, because a file only
defines procedures, and nor does stopping a program. Only `quiet`
silences the voices, and it leaves their settings alone too.

That's handy while you experiment, but it can catch out a program. A
tremolo left on voice 17 from trying the examples above makes every
later tune on voice 17 dip in volume, even after you load a new
file, until the X16 is restarted. So a program that plays music should
set everything it relies on, including the things it wants off:

```logo
to my.voices
foreach [17 18 19] [settremolo ? 0 setvibrato ? 0 setpan ? "both]
(setwobble 5 "triangle)
setinstrument 17 48
setvibrato 17 2
end
```

Chapter 54 sets its voices up in one procedure, `sound.setup`, which
is the place for lines like these.

## Things to try

- Play `four.chords` on the FM voices with a different instrument on
  each voice, and find a mix you like.
- Change `chord` so it plays the notes one after another, quickly, as
  a harp does: an **arpeggio**.
- Make a church organ (instrument 19) with a slow tremolo.
- Play a tune on the FM chip and a bass on the PSG's triangle wave.
- Find the slowest wobble that still sounds like vibrato, not like a
  wrong note.
