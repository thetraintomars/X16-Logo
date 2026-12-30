# Sound and music

The X16 has two sound chips: one makes simple waves on 16 voices, the
other is a synthesizer with 8 voices that can sound like instruments.
X16 Forth plays both, with the same words as X16 Logo: single tones,
notes on any voice, tunes in a written notation, and whole songs with
drums.

## A tone

`TONE` ( hz ticks -- ) plays a square wave: hz is how high (440 is the
A that orchestras tune to), and ticks how long, in sixtieths of a
second. Forth waits until it has finished:

```forth
440 30 tone
```

A tune of tones is a list of them:

```forth
: beeps ( -- )  262 15 tone 330 15 tone 392 15 tone 523 30 tone ;
beeps
```

`BGTONE` ( hz ticks -- ) is the same, but in the *background*: Forth
goes straight on while the sound plays, and several queue up one after
the other. `0` hz is a rest. `SOUND?` says whether anything is still
playing, and `QUIET` stops everything:

```forth
262 20 bgtone 0 10 bgtone 262 20 bgtone
sound? .
quiet sound? .
```

```text
-1
0
```

## Notes and voices

`NOTE` ( voice pitch ticks -- ) plays a note on one of the 24 voices: 1
to 16 are the first chip's, 17 to 24 the synthesizer's. A pitch can be
a number of hertz, as with `TONE`, but musical notes are easier as MIDI
numbers, which `MIDI` ( n -- pitch ) turns into pitches: 60 is middle C,
and each number up is a semitone, so 62 is D, 64 E, 72 the next C up.

```forth
: scale ( voice -- )  73 60 do dup i midi 10 note loop drop ;
1 scale
```

Notes on different voices play at the same time, and `NOTE` doesn't
wait, so a chord is three notes started together:

```forth
: chord ( -- )  1 60 midi 60 note  2 64 midi 60 note  3 67 midi 60 note ;
chord
```

Each voice can be changed: `SETWAVE` ( voice wave -- ) gives it a
different sound (0 square, 1 triangle, 2 saw, 3 noise),
`SETVOLUME` ( voice n -- ) how loud (0 to 63), and `SETENVELOPE` ( voice
attack decay sustain release -- ) how the note starts and fades:

```forth
1 1 setwave  1 40 setvolume
1 scale
4 3 setwave  4 72 midi 10 note
```

The last is noise: a drum-like hiss.

## PLAY

`PLAY` ( addr len -- ) plays a tune written in the X16's music notation,
the same as BASIC's `FMPLAY`, on the synthesizer: note letters, `O` and
a number for the octave, `L` and a number for the length (4 a quarter
note, 8 an eighth), `R` a rest.

```forth
s" o4 l8 c d e f g4 g4 a a a a g2" play
```

`INSTRUMENT` ( n -- ) picks the synthesizer's sound for `PLAY`, one of
the X16's 163 built-in instruments (0 to 162): 0 is a piano, 40 a
violin, 73 a flute. `BGPLAY` plays in the background, as `BGTONE` does.

```forth
73 instrument
s" o5 l4 e d c d e e e2" play
0 instrument
```

## Songs

A *song* is made of *patterns*: a few bars of music for several voices
at once, looped and joined. `PATTERN` starts one, each `TRACK:` line
gives one voice its notes, and `END-PATTERN` keeps it. A track is
*steps*, each a quarter of a beat: a note name (`c4`, `e4`, `g+4` for
G sharp), `-` to hold the note on, `.` for silence.

```forth
pattern verse
1 track: c4 - e4 - g4 - e4 - c4 - e4 - g4 - - -
2 track: c3 - - - - - - - g2 - - - - - - -
kit track: kick . hat . snare . hat . kick . hat . snare . hat .
end-pattern
```

`KIT` is the drum kit's track, its steps the names of drums. `PLAYSONG`
( addr len -- ) plays patterns by name, in the background, and
`LOOPSONG` plays them over and over until `STOPSONG`:

```forth
120 settempo
s" verse verse" playsong
song? .
stopsong song? .
```

```text
-1
0
```

`SETTEMPO` ( bpm -- ) sets the speed in beats a minute.

## Things to try

1. Play the scale downwards, from 72 to 60.
2. Make `CHORD` take the lowest note's MIDI number, and play a C, F and
   G chord in turn (60, 65 and 67).
3. Write a pattern for a tune you know, with a bass line on a second
   voice.
4. Use `BGTONE` in a loop to make a siren that goes up and down while
   Forth prints something.
