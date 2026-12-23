# 49. Rhythm and drums

A drum has hardly any pitch: it's a bang, a click or a hiss, and what
matters is when it happens. This chapter makes drum sounds on both
chips and plays them in time.

## Beats and tempo

Music is counted in **beats**, the steady pulse you tap your foot to.
The **tempo** is how many beats there are in a minute. At 120 beats a
minute there are two a second, so one beat lasts 30 sixtieths of a
second:

| Tempo | One beat | A quarter of a beat |
|---|---|---|
| 60 | 60 | 15 |
| 90 | 40 | 10 |
| 120 | 30 | 7.5 |
| 150 | 24 | 6 |

Beats are grouped into **bars**, usually of four. Drummers split each
beat in four too, into **steps**, so a bar of four beats has 16 steps.
That's the grid a drum machine works on, and the built-in tracker in
chapter 51 uses it as well.

## Drums from the PSG

The PSG's `"noise` wave is a hiss, and an envelope turns a hiss into a
drum. A very short one is a **hi-hat**, the "tss" that keeps time; a
longer one is a **snare**, the "crack":

```logo
setwave 1 "noise
setenvelope 1 [0 3 0 2]
setwave 2 "noise
setenvelope 2 [0 12 0 8]
```

```logo
note 1 "c7 1 wait 15
note 2 "c5 1 wait 15
note 1 "c7 1 wait 15
note 2 "c5 1
```

The pitch changes the colour of the hiss: high for a hi-hat, lower for
a snare. A length of 1 is enough, since the envelope's decay and
release make the sound.

A **kick drum**, the deep "boom", needs a pitch: a low triangle wave
that dies away fast.

```logo
setwave 3 "triangle
setenvelope 3 [0 8 0 4]
note 3 "c2 1
```

## A beat in a word

A drum part is easy to write as a word with one character a step: `x`
for a hit and `.` for nothing. This is the classic rock beat, kick on
beats 1 and 3, snare on 2 and 4, and hi-hat on every half beat:

```logo
make "kick  "x.......x.......
make "snare "....x.......x...
make "hat   "x.x.x.x.x.x.x.x.
```

Each word has 16 characters, one bar. `drums` plays a bar, one step
at a time, hitting every drum whose word has an `x` at that step:

```logo
to hit :pattern :step :voice :pitch
if equalp item :step :pattern "x [note :voice :pitch 1]
end

to drums :steplength
for [step 1 16] [
  hit :kick :step 3 "c2
  hit :snare :step 2 "c5
  hit :hat :step 1 "c7
  wait :steplength
]
end
```

```logo
repeat 2 [drums 8]
```

A step of 8 sixtieths is a tempo of about 112. Change the words and
the beat changes: `"x..x..x.x..x..x.` for the kick is a lot funkier.

## Drums from the FM chip

The FM chip's instruments from 128 on are mostly drums and
percussion. Some favourites:

| Number | Drum | | Number | Drum |
|---|---|---|---|---|
| 134 | kick | | 141 | open hi-hat |
| 135 | rim | | 142 | crash cymbal |
| 136 | snare | | 143 | ride cymbal |
| 137 | clap | | 145 | tambourine |
| 138 | tom | | 147 | bongo |
| 139 | closed hi-hat | | 157 | jingle bell |

The *Commander X16 Programmer's Reference Guide* lists them all, in
its sound appendix. Each drum needs a voice of its own, set to that
instrument:

```logo
setinstrument 17 134
setinstrument 18 136
setinstrument 19 139
```

```logo
note 17 "c2 4 wait 15
note 19 "c4 4 wait 15
note 18 "c3 4 wait 15
note 19 "c4 4
```

Many of these drums only sound right at certain pitches, so try a few
octaves of each and keep what you like. A tom played at `"c2`, `"g2`
and `"c3` makes a drum fill:

```logo
setinstrument 20 138
foreach [c3 a2 g2 e2 c2] [note 20 ? 4 wait 8]
```

Six FM voices are free (17 to 22), so an FM drum kit uses some of the
voices a tune would like to have. PSG drums leave the FM chip for the
instruments, and there are 14 free PSG voices.

Choosing instruments and voices by hand is the long way round. Chapter
51's songs have a drum kit built in, which plays these same drums by
name, `kick` or `snare`, and finds voices for them itself.

## Louder and softer hits

A drummer doesn't hit every note the same. Hitting the off-beats a
little softer gives a beat its swing. `setvolume` changes a voice's
volume between hits:

```logo
to hat.bar
repeat 8 [
  setvolume 1 ifelse oddp repcount [63] [35]
  note 1 "c7 1 wait 8
]
setvolume 1 63
end

to oddp :n
output equalp remainder :n 2 1
end
```

```logo
hat.bar
```

Chapter 51's patterns give each step a volume of its own, which is
tidier.

## Things to try

- Write a beat with the snare on every step for the last beat of the
  bar: a **drum roll** into the next bar.
- Make `drums` take the three words as inputs, so one procedure plays
  any beat.
- Try the FM claps (137) in place of the snare.
- Make a kick drum on the PSG that drops in pitch: three very quick
  notes, each lower than the last.
- Find the FM instrument that sounds most like a cowbell, and give a
  beat more cowbell.
