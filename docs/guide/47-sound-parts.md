# 47. What a sound is made of

Chapter 7 played notes with TONE, BGTONE and PLAY. Those are quick
ways in, but each one plays a fixed kind of sound on a fixed voice.
This part of the guide opens the sound chips up: you choose the voice,
the shape of the wave, how loud it is, which speaker it comes from,
and how each note starts and fades. Then later chapters put several
voices together, add drums, and play whole songs in the background.

## Voices

A **voice** is one sound at a time: one note of a chord, or the bass,
or the drums. The X16 has 24 of them, numbered 1 to 24:

| Voices | Chip | What they sound like |
|---|---|---|
| 1 to 16 | the PSG, part of the VERA chip | simple electronic waves you shape yourself |
| 17 to 24 | the FM chip, the YM2151 | instruments: piano, bass, flute, drums and 159 more |

Four of them are already used by chapter 7's commands: TONE plays on
voice 16, BGTONE on 15, PLAY on 24 and BGPLAY on 23. Voices 1 to 14
and 17 to 22 are free for you. You can use the other four as well, but
the two commands would then cut into each other.

This chapter is about voices 1 to 16. Chapter 48 adds the FM voices.

## NOTE

`note` plays one note on one voice. It takes three inputs: the voice,
the pitch, and how long the note lasts, in sixtieths of a second:

```logo
note 1 440 30
```

Unlike TONE, `note` doesn't wait for the note to end: the X16 plays it
in the background, and Logo carries on at once. So two notes on two
voices sound together:

```logo
note 1 440 60
note 2 550 60
```

A new note on a voice that's still playing cuts the old one off. To
play a tune on one voice, wait between the notes:

```logo
note 1 262 15 wait 15
note 1 330 15 wait 15
note 1 392 30
```

## Note names

Pitches can be numbers of hertz, as with TONE, or **note names**. A
note name is a letter and an octave number, so `"c4` is the C in the
middle of the piano keyboard, `"a4` is the A above it (440 hertz), and
`"c5` is the next C up:

```logo
note 1 "c4 15 wait 15
note 1 "e4 15 wait 15
note 1 "g4 15 wait 15
note 1 "c5 30
```

| Write | Means |
|---|---|
| `"c4` | C in octave 4, middle C |
| `"c+4` or `"c#4` | C sharp: a semitone higher |
| `"b-3` | B flat: a semitone lower |
| `"c0` to `"b8` | the octaves, from too low to hear to very high |

Each octave starts at C, so `"b3` is just below `"c4`. The letters
are the same as PLAY's. Leave the octave number out and the note is in
octave 4: `"g` is the same as `"g4`. Unlike PLAY, there's no "octave
so far": each note says its own octave, or means 4.

A list of note names makes a tune easy to write down:

```logo
to tune :voice :notes :length
foreach :notes [note :voice ? :length wait :length]
end
```

```logo
tune 1 [c4 d4 e4 c4 c4 d4 e4 c4] 15
```

## Waveforms

A sound is the air shaking, and the **waveform** is the shape of that
shaking. Different shapes sound different even at the same pitch.
`setwave` chooses one for a voice:

| Wave | Sounds like |
|---|---|
| `"square` | hollow and buzzy, like old games: every voice starts with it |
| `"triangle` | soft and round, like a flute or a whistle |
| `"saw` | bright and harsh, like a brass band or a string section |
| `"noise` | a hiss with no pitch, for drums, wind and explosions |

Hear them one after another:

```logo
foreach [square triangle saw noise] [setwave 1 ? note 1 "a3 40 wait 50]
setwave 1 "square
```

A square wave has a second setting, its **pulse width**: how much of
each shake is up and how much is down. `setpulse` takes 0 to 63. At 63,
where every voice starts, up and down are even. Smaller numbers make a
thinner, nasal sound:

```logo
foreach [63 32 16 8 2] [setpulse 1 ? note 1 "a3 30 wait 35]
setpulse 1 63
```

## Volume and panning

`setvolume` takes 0 (silent) to 63 (the loudest, where every voice
starts). `setpan` sends a voice to the `"left` speaker, the `"right`
one, or `"both`:

```logo
setvolume 1 30
setpan 1 "left
note 1 "c4 30 wait 40
setpan 1 "right
note 1 "c4 30 wait 40
setpan 1 "both
setvolume 1 63
```

A quieter voice for an accompaniment lets the tune stand out.

## Envelopes

So far every note has started at full volume and stopped dead. Real
instruments don't do that. A piano string is loudest the moment it's
struck, then dies away; a violin can start softly and swell. The way a
note's volume changes over time is its **envelope**, and it's made of
four parts:

1. **Attack**: how long the note takes to rise from silence to full
   volume.
2. **Decay**: how long it then takes to fall to the sustain level.
3. **Sustain**: the volume it stays at, 0 to 63, for as long as the
   note is held.
4. **Release**: how long it takes to fade to silence after the note
   ends.

Attack, decay and release are in sixtieths of a second. `setenvelope`
takes all four in a list. Every voice starts with `[0 0 63 0]`: on at
once, full volume, off at once, like an organ.

```logo
setenvelope 1 [0 20 0 0]
note 1 "c4 60
```

That's a **pluck**: no attack, so it starts at once, then a quick
decay to a sustain of 0. It sounds like a harp or a guitar, even
though the note is a whole second long. Here are some more to try:

| Envelope | Sounds like |
|---|---|
| `[0 20 0 0]` | a pluck, a harp |
| `[0 40 20 30]` | a piano: loud, then quieter while held, then a fade |
| `[30 0 63 30]` | a swell, like strings or a choir |
| `[0 0 63 60]` | an organ with an echo |
| `[0 4 0 0]` | a click, for drums (chapter 49) |

```logo
setenvelope 1 [30 0 63 30]
setwave 1 "saw
tune 1 [c4 e4 g4 c5] 30
```

The release comes after the note's length, so a note with a long
release goes on sounding after `note` said it ended. A note of length 0
plays nothing at all.

The sustain level is a share of the voice's volume, so `setvolume`
still makes the whole note quieter or louder.

## Holding a note: NOTEON and NOTEOFF

`note` decides how long a note lasts when it starts. Sometimes you
don't know yet: a note in a game might last as long as a key is held
down. `noteon` starts a note and holds it at its sustain level until
`noteoff` lets it go, and then the release begins:

```logo
setenvelope 1 [10 10 40 60]
noteon 1 "a3
wait 90
noteoff 1
```

`voicep` (or `voice?`) says whether a voice is still sounding, release
and all:

```logo
note 1 "c4 10
print voicep 1
wait 90
print voicep 1
```

```text
true
false
```

`quiet` silences every voice at once, and so does the STOP key.

Put the voice back the way it started before going on:

```logo
setwave 1 "square
setenvelope 1 [0 0 63 0]
```

## A keyboard

With `readchar` from chapter 19, the X16's keys can be an organ. Each
key in the row `asdfghjk` plays one note of a scale, and any other key
stops:

```logo
to organ
setwave 1 "triangle
setenvelope 1 [2 10 40 20]
organ.loop
end

to organ.loop
localmake "key readchar
localmake "place member :key "asdfghjk
if emptyp :place [stop]
note 1 item 9 - count :place [c4 d4 e4 f4 g4 a4 b4 c5] 20
organ.loop
end
```

```logo norun
organ
```

`member` outputs the rest of the word from the key on, so its length
says which key it was: 8 letters left for `a`, 1 for `k`.

## Things to try

- Make an envelope that sounds like a bell: no attack and a long
  release.
- Play the same tune on all four waveforms, one after another, and
  decide which suits it best.
- Change `organ` so each key plays on a different voice, and holding a
  chord becomes possible. (Hint: NOTEON in place of NOTE.)
- Make a tune that moves from the left speaker to the right, a little
  at a time.
- Use `voicep` to wait until a long release has finished before
  playing the next note.
